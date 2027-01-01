#ifndef BREWPROCESS_H
#define BREWPROCESS_H

#include <algorithm>
#include <display/core/constants.h>
#include <display/core/predictive.h>
#include <display/core/process/Process.h>
#include <display/models/profile.h>

class BrewProcess : public Process {
  public:
    Profile profile;
    ProcessTarget target;
    double brewDelay;
    unsigned int phaseIndex = 0;
    Phase currentPhase;
    ProcessPhase processPhase = ProcessPhase::RUNNING;
    unsigned long processStarted = 0;
    unsigned long currentPhaseStarted = 0;
    unsigned long previousPhaseFinished = 0;
    unsigned long finished = 0;
    PhaseExitReason lastExitReason = PhaseExitReason::NONE; // why the most recent phase ended (for shot history)
    bool holdPhase = false;                                 // phase 0 runs until release() (hold-to-flush, GM-201)
    bool releaseRequested = false;
    double phaseStartVolume = 0;
    double currentVolume = 0;  // most recent volume pushed
    double volumeBaseline = 0; // the shot's zero point; see updateVolume()
    bool volumeBaselineSet = false;
    float currentFlow = 0.0f;
    float currentPressure = 0.0f;
    float waterPumped = 0.0f;
    float phaseStartedPumped = 0.0f;
    VolumetricRateCalculator volumetricRateCalculator{PREDICTIVE_TIME};

    explicit BrewProcess(Profile profile, ProcessTarget target, double brewDelay = 0.0)
        : profile(profile), target(target), brewDelay(brewDelay) {
        currentPhase = profile.phases.at(phaseIndex);
        processStarted = millis();
        currentPhaseStarted = millis();
        phaseStartPressure = currentPhase.transition.adaptive ? currentPressure : 0;
        phaseStartFlow = currentPhase.transition.adaptive ? currentFlow : 0;
        computeEffectiveTargetsForCurrentPhase();
    }

    void updateVolume(double volume) override { // called even after the Process is no longer active
        currentVolume = volume;
        if (processPhase != ProcessPhase::FINISHED) { // only store measurements while active
            // Lowest reading of the shot is its zero point. A tare is requested at the start, but it
            // travels over BLE and lands 0.3-0.5 s later, so the opening readings still carry whatever
            // was standing on the scale - and targets are evaluated from the first 100 ms tick. Starting
            // from the first reading makes that weight cancel out; tracking downwards afterwards lets the
            // tare pull the zero point to zero when it does land, so the rest of the shot is measured
            // exactly as before. Extraction only adds, so nothing belonging to the shot can lower it.
            if (!volumeBaselineSet || volume < volumeBaseline) {
                volumeBaseline = volume;
                volumeBaselineSet = true;
            }
            volumetricRateCalculator.addMeasurement(relativeVolume());
        }
    }

    // Volume this shot has added. Profiles state volumetric targets in these terms, so every
    // measurement compared against one has to be expressed the same way.
    double relativeVolume() const { return max(0.0, currentVolume - volumeBaseline); }

    void updatePressure(float pressure) { currentPressure = pressure; }

    void updateFlow(float flow) { currentFlow = flow; }

    void updateWaterPumped(float waterPumped) { this->waterPumped = waterPumped; }

    unsigned long getTotalDuration() const { return profile.getTotalDuration() * 1000L; }

    unsigned long getPhaseDuration() const { return static_cast<long>(currentPhase.duration) * 1000L; }

    // Live targets from the manual pad. As in a profile, a limit of 0 means unlimited, so the target is the value above 0.
    void setManualTarget(float pressure, float flow) {
        currentPhase.pumpAdvanced.target = pressure > 0.0f ? PumpTarget::PUMP_TARGET_PRESSURE : PumpTarget::PUMP_TARGET_FLOW;
        effectivePressure = pressure;
        effectiveFlow = flow;
    }

    // Stopped by hand: ends the process for good instead of leaving it running as the last process.
    void stop() {
        lastExitReason = PhaseExitReason::ABORTED;
        processPhase = ProcessPhase::FINISHED;
        finished = millis();
    }

    // Ends a held first phase; no-op for every other process so callers need not check.
    void release() {
        if (holdPhase && phaseIndex == 0)
            releaseRequested = true;
    }

    // Reason the current phase is done, or PhaseExitReason::NONE if it should keep running.
    PhaseExitReason currentPhaseExitReason() {
        if (millis() - currentPhaseStarted > BREW_SAFETY_DURATION_MS) {
            return PhaseExitReason::SAFETY;
        }
        if (releaseRequested) {
            return PhaseExitReason::HOLD_RELEASED;
        }
        double volume = relativeVolume();
        if (volume > 0.0) {
            double currentRate = volumetricRateCalculator.getRate();
            double predictedAddedVolume = currentRate * brewDelay;
            predictedAddedVolume = std::clamp(predictedAddedVolume, 0.0, 8.0);
            volume += predictedAddedVolume;
        }
        float timeInPhase = static_cast<float>(millis() - currentPhaseStarted) / 1000.0f;
        return currentPhase.isFinished(target == ProcessTarget::VOLUMETRIC, volume, timeInPhase, currentFlow, currentPressure,
                                       waterPumped - phaseStartedPumped, profile.type, profile.dose);
    }

    bool isCurrentPhaseFinished() { return currentPhaseExitReason() != PhaseExitReason::NONE; }

    bool isUtility() const { return profile.utility; }

    double getBrewVolume() const { return profile.getTotalVolume(); }

    double getNewDelayTime() {
        double newDelay = brewDelay + volumetricRateCalculator.getOvershootAdjustMillis(getBrewVolume(), relativeVolume());
        if (newDelay <= 0.0 || newDelay >= PREDICTIVE_TIME) {
            return -1;
        }
        return newDelay;
    }

    bool isRelayActive() override {
        if (processPhase == ProcessPhase::FINISHED) {
            return false;
        }
        return currentPhase.valve;
    }

    bool isAltRelayActive() override { return false; }

    float getPumpValue() override {
        if (processPhase == ProcessPhase::FINISHED) {
            return 0.0f;
        }
        return currentPhase.pumpIsSimple ? currentPhase.pumpSimple : 100.0f;
    }

    bool isAdvancedPump() const { return processPhase != ProcessPhase::FINISHED && !currentPhase.pumpIsSimple; }

    [[nodiscard]] PumpTarget getPumpTarget() const { return currentPhase.pumpAdvanced.target; }

    float getPumpPressure() const {
        if (!isAdvancedPump())
            return 0.0f;
        const float startVal = phaseStartPressure;
        const float endVal = effectivePressure;
        const float a = transitionAlpha();
        return startVal + (endVal - startVal) * a;
    }

    float getPumpFlow() const {
        if (!isAdvancedPump())
            return 0.0f;
        const float startVal = phaseStartFlow;
        const float endVal = effectiveFlow;
        const float a = transitionAlpha();
        return startVal + (endVal - startVal) * a;
    }

    float getTemperature() const {
        if (currentPhase.temperature > 0.0f) {
            return currentPhase.temperature;
        }
        return profile.temperature;
    }

    void progress() override {
        // Progress should be called around every 100ms, as defined in PROGRESS_INTERVAL, while the Process is active
        PhaseExitReason reason;
        while ((reason = currentPhaseExitReason()) != PhaseExitReason::NONE && processPhase == ProcessPhase::RUNNING) {
            previousPhaseFinished = millis();
            lastExitReason = reason; // record why this phase ended for the shot history transition
            releaseRequested = false;
            if (phaseIndex + 1 < profile.phases.size()) {
                phaseStartedPumped = waterPumped;
                phaseIndex++;
                Phase nextPhase = profile.phases.at(phaseIndex);
                phaseStartVolume = relativeVolume();
                phaseStartPressure = nextPhase.transition.adaptive ? currentPressure : getPumpPressure();
                phaseStartFlow = nextPhase.transition.adaptive ? currentFlow : getPumpFlow();
                currentPhase = nextPhase;
                currentPhaseStarted = millis();
                computeEffectiveTargetsForCurrentPhase();
            } else {
                processPhase = ProcessPhase::FINISHED;
                finished = millis();
            }
        }
    }

    bool isActive() override { return processPhase == ProcessPhase::RUNNING; }

    bool isComplete() override {
        if (target == ProcessTarget::TIME) {
            return !isActive();
        }
        return processPhase == ProcessPhase::FINISHED && millis() - finished > PREDICTIVE_TIME;
    }

    int getType() override { return MODE_BREW; }

  private:
    float phaseStartPressure = 0.0f;
    float phaseStartFlow = 0.0f;

    float effectivePressure = 0.0f;
    float effectiveFlow = 0.0f;

    static float easeLinear(float t) { return t; }
    static float easeIn(float t) { return t * t; }
    static float easeOut(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }
    static float easeInOut(float t) { return (t < 0.5f) ? 2.0f * t * t : 1.0f - 2.0f * (1.0f - t) * (1.0f - t); }

    float applyEasing(float t, TransitionType type) const {
        if (t <= 0.0f)
            return 0.0f;
        if (t >= 1.0f)
            return 1.0f;
        switch (type) {
        case TransitionType::LINEAR:
            return easeLinear(t);
        case TransitionType::EASE_IN:
            return easeIn(t);
        case TransitionType::EASE_OUT:
            return easeOut(t);
        case TransitionType::EASE_IN_OUT:
            return easeInOut(t);
        case TransitionType::INSTANT:
        default:
            return 1.0f;
        }
    }

    void computeEffectiveTargetsForCurrentPhase() {
        if (currentPhase.pumpIsSimple) {
            effectivePressure = 0.0f;
            effectiveFlow = 0.0f;
            return;
        }

        // If the profile requests -1, use the *measured* value at the moment the phase starts.
        effectivePressure =
            (currentPhase.pumpAdvanced.pressure == -1.0f) ? phaseStartPressure : currentPhase.pumpAdvanced.pressure;
        effectiveFlow = (currentPhase.pumpAdvanced.flow == -1.0f) ? phaseStartFlow : currentPhase.pumpAdvanced.flow;
        if (currentPhase.pumpAdvanced.target == PumpTarget::PUMP_TARGET_FLOW) {
            phaseStartPressure = effectivePressure;
        } else {
            phaseStartFlow = effectiveFlow;
        }
    }

    float transitionAlpha(float startValue, float endValue) const {
        float t = startValue / endValue;
        return applyEasing(t, currentPhase.transition.type);
    }

    float transitionAlphaByTime() const {
        float dur_s = currentPhase.transition.duration;
        if (dur_s <= 0.0f) {
            dur_s = currentPhase.duration; // If the transition has no duration, use the phase duration
        }
        if (dur_s <= 0.0f) {
            return 1.0f;
        }
        const unsigned long elapsedMs = millis() - currentPhaseStarted;
        return transitionAlpha(elapsedMs, dur_s * 1000.0f);
    }

    float transitionAlpha() const {
        if (currentPhase.transition.type == TransitionType::INSTANT) {
            return 1.0f;
        }
        float endValue = 0.0f;
        float startValue = 0.0f;
        if (currentPhase.transition.target == TransitionTarget::VOLUMETRIC && target == ProcessTarget::VOLUMETRIC) {
            endValue = currentPhase.transition.duration;
            if (endValue <= 0.0f && currentPhase.hasVolumetricTarget()) {
                endValue = currentPhase.getVolumetricTarget().value - phaseStartVolume;
            }
            startValue = max(0.0, relativeVolume() - phaseStartVolume);
        }
        if (currentPhase.transition.target == TransitionTarget::PUMPED) {
            endValue = currentPhase.transition.duration;
            if (endValue <= 0.0f && currentPhase.hasPumpedTarget()) {
                endValue = currentPhase.getPumpedTarget().value;
            }
            startValue = waterPumped - phaseStartedPumped;
        }
        if (endValue > 0.0f) {
            return transitionAlpha(startValue, endValue);
        }
        return transitionAlphaByTime();
    }
};

#endif // BREWPROCESS_H
