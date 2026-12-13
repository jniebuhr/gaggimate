#ifndef BREWPROCESS_H
#define BREWPROCESS_H

#include <algorithm>
#include <cmath>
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
    double currentVolume = 0; // most recent volume pushed
    float currentFlow = 0.0f;
    float currentPressure = 0.0f;
    float waterPumped = 0.0f;
    float phaseStartedPumped = 0.0f;
    float shotStartedPumped = 0.0f;
    float relativeScaleGain = 0.0f;
    float smoothedOutflow = 0.0f;
    float adaptiveFlowCorrection = 0.0f;
    unsigned long lastScaleSampleAt = 0;
    unsigned long lastAdaptiveUpdateAt = 0;
    unsigned long adaptiveConditionSince = 0;
    bool hasScaleBaseline = false;
    bool hasFirstDrop = false;
    bool adaptivePumpPaused = false;
    bool adaptiveShotCapped = false;
    bool adaptiveRecoveryActive = false;
    float adaptiveRecoveryFlow = 0.0f;
    bool hasPreviousPhaseTemperature = false;
    float previousPhaseTemperature = 0.0f;
    VolumetricRateCalculator volumetricRateCalculator{PREDICTIVE_TIME};

    explicit BrewProcess(Profile profile, ProcessTarget target, double brewDelay = 0.0)
        : profile(profile), target(target), brewDelay(brewDelay) {
        currentPhase = profile.phases.at(phaseIndex);
        processStarted = millis();
        currentPhaseStarted = millis();
        shotStartedPumped = waterPumped;
        phaseStartPressure = currentPhase.transition.adaptive ? currentPressure : 0;
        phaseStartFlow = currentPhase.transition.adaptive ? currentFlow : 0;
        computeEffectiveTargetsForCurrentPhase();
    }

    void updateVolume(double volume) override { // called even after the Process is no longer active
        currentVolume = volume;
        if (processPhase != ProcessPhase::FINISHED) { // only store measurements while active
            volumetricRateCalculator.addMeasurement(volume);
        }
    }

    void updatePressure(float pressure) { currentPressure = pressure; }

    void updateFlow(float flow) { currentFlow = flow; }

    void updateWaterPumped(float waterPumped) {
        this->waterPumped = waterPumped;
        updateAdaptivePauseState();
    }

    // Called only for accepted physical scale samples, never from the 100 ms
    // service loop. The first sample establishes a baseline; tare/backward or
    // implausible jumps reset the rate estimate instead of driving the pump.
    void updateScaleSample(unsigned long timestamp, float weight) {
        if (!profile.adaptive.enabled || !std::isfinite(weight) || weight < 0.0f || weight > 5000.0f)
            return;
        if (!hasScaleBaseline || weight + 0.2f < lastScaleWeight || weight - lastScaleWeight > 20.0f) {
            const bool recoveringFromReset = hasScaleBaseline;
            if (recoveringFromReset)
                scaleGainOffset = relativeScaleGain;
            lastScaleWeight = weight;
            scaleBaselineWeight = weight;
            lastScaleSampleAt = timestamp;
            hasScaleBaseline = true;
            relativeScaleGain = scaleGainOffset;
            smoothedOutflow = 0.0f;
            adaptiveFlowCorrection = 0.0f;
            adaptivePumpPaused = recoveringFromReset;
            adaptiveRecoveryActive = true;
            adaptiveRecoveryFlow = 0.0f;
            hasFirstDrop = false;
            lastAdaptiveUpdateAt = timestamp;
            return;
        }
        const unsigned long elapsed = timestamp - lastScaleSampleAt;
        const float delta = weight - lastScaleWeight;
        lastScaleWeight = weight;
        lastScaleSampleAt = timestamp;
        if (elapsed > profile.adaptive.staleSampleMs) {
            // A late sample is a new rate baseline, not evidence of a high-flow
            // interval. Preserve cumulative gain/retention while recovering from zero.
            scaleGainOffset = relativeScaleGain;
            scaleBaselineWeight = weight;
            relativeScaleGain = scaleGainOffset;
            smoothedOutflow = 0.0f;
            adaptiveFlowCorrection = 0.0f;
            adaptivePumpPaused = false;
            adaptiveRecoveryActive = true;
            adaptiveRecoveryFlow = 0.0f;
            updateAdaptivePauseState();
            lastAdaptiveUpdateAt = timestamp;
            return;
        }
        if (delta < 0.0f || delta > 20.0f || elapsed < 50 || elapsed > 5000) {
            smoothedOutflow = 0.0f;
            adaptiveFlowCorrection = 0.0f;
            if (elapsed > profile.adaptive.staleSampleMs) {
                adaptivePumpPaused = false;
                adaptiveRecoveryActive = true;
                adaptiveRecoveryFlow = 0.0f;
            }
            return;
        }
        relativeScaleGain = scaleGainOffset + std::max(0.0f, weight - scaleBaselineWeight);
        const float measured = delta * 1000.0f / static_cast<float>(elapsed); // g/s ~= ml/s
        smoothedOutflow = smoothedOutflow * 0.65f + measured * 0.35f;
        if (relativeScaleGain >= 0.4f)
            hasFirstDrop = true;
        updateAdaptivePauseState();

        if (adaptiveRecoveryActive && !adaptivePumpPaused) {
            const float base = getBasePumpFlow();
            const float slew = profile.adaptive.correctionSlewPerSecond > 0.0f ? profile.adaptive.correctionSlewPerSecond : 0.2f;
            const float dt = std::clamp(static_cast<float>(elapsed) / 1000.0f, 0.05f, 5.0f);
            adaptiveRecoveryFlow = std::min(base, adaptiveRecoveryFlow + slew * dt);
            if (adaptiveRecoveryFlow >= base)
                adaptiveRecoveryActive = false;
        }

        if (!hasFirstDrop || currentPhase.pumpIsSimple || currentPhase.pumpAdvanced.target != PumpTarget::PUMP_TARGET_FLOW ||
            currentPhase.adaptive.targetOutflow <= 0.0f || profile.adaptive.maxFlowCorrection <= 0.0f ||
            profile.adaptive.correctionSlewPerSecond <= 0.0f) {
            adaptiveFlowCorrection = 0.0f;
            return;
        }
        const float base = getBasePumpFlow();
        if (base <= 0.0f) {
            adaptiveFlowCorrection = 0.0f;
            return;
        }
        const float error = currentPhase.adaptive.targetOutflow - smoothedOutflow;
        const float desired = std::clamp(error * 0.20f, -profile.adaptive.maxFlowCorrection, profile.adaptive.maxFlowCorrection);
        const float dt = std::clamp(static_cast<float>(elapsed) / 1000.0f, 0.05f, 5.0f);
        const float maxStep = profile.adaptive.correctionSlewPerSecond * dt;
        adaptiveFlowCorrection += std::clamp(desired - adaptiveFlowCorrection, -maxStep, maxStep);
        adaptiveFlowCorrection =
            std::clamp(adaptiveFlowCorrection, -profile.adaptive.maxFlowCorrection, profile.adaptive.maxFlowCorrection);
        lastAdaptiveUpdateAt = timestamp;
    }

    float getEstimatedRetention() const {
        const float pumped = std::max(0.0f, waterPumped - shotStartedPumped);
        return std::max(0.0f, pumped - relativeScaleGain); // ml ~= g
    }

    void updateAdaptivePauseState() {
        if (!profile.adaptive.enabled) {
            adaptivePumpPaused = false;
            return;
        }
        if (!hasScaleBaseline || profile.adaptive.staleSampleMs == 0 || lastScaleSampleAt == 0 ||
            millis() - lastScaleSampleAt > profile.adaptive.staleSampleMs) {
            adaptivePumpPaused = true;
            return;
        }
        if (profile.adaptive.pauseRetentionMl <= profile.adaptive.resumeRetentionMl) {
            adaptivePumpPaused = false;
            return;
        }
        const float retention = getEstimatedRetention();
        if (!adaptivePumpPaused && retention >= profile.adaptive.pauseRetentionMl)
            adaptivePumpPaused = true;
        if (adaptivePumpPaused && retention <= profile.adaptive.resumeRetentionMl)
            adaptivePumpPaused = false;
    }

    bool isAdaptivePumpPaused() const {
        if (!profile.adaptive.enabled)
            return false;
        if (adaptiveShotCapped)
            return true;
        if (!hasScaleBaseline || profile.adaptive.staleSampleMs == 0 || lastScaleSampleAt == 0 ||
            millis() - lastScaleSampleAt > profile.adaptive.staleSampleMs)
            return true;
        return adaptivePumpPaused;
    }

    bool isAdaptiveRecoveryActive() const { return profile.adaptive.enabled && adaptiveRecoveryActive; }

    unsigned long getTotalDuration() const { return profile.getTotalDuration() * 1000L; }

    unsigned long getPhaseDuration() const { return static_cast<long>(currentPhase.duration) * 1000L; }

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
        if (profile.adaptive.enabled &&
            ((profile.adaptive.maxShotSeconds > 0 && millis() - processStarted >= profile.adaptive.maxShotSeconds * 1000UL) ||
             (profile.adaptive.pausePumpedMl > 0.0f && waterPumped - shotStartedPumped >= profile.adaptive.pausePumpedMl))) {
            adaptiveShotCapped = true;
            return PhaseExitReason::SAFETY;
        }
        if (profile.adaptive.enabled && currentPhase.adaptive.fallbackDuration > 0.0f &&
            static_cast<float>(millis() - currentPhaseStarted) / 1000.0f >= currentPhase.adaptive.fallbackDuration) {
            return PhaseExitReason::DURATION;
        }
        if (adaptivePhaseConditionReached())
            return PhaseExitReason::TARGET_FLOW;
        double volume = currentVolume;
        if (volume > 0.0) {
            double predictedAddedVolume = 0.0;
            const bool finalAdaptiveTail = profile.adaptive.enabled && phaseIndex + 1 == profile.phases.size() && hasFirstDrop &&
                                           profile.adaptive.tailSeconds > 0.0f && lastScaleSampleAt > 0 &&
                                           millis() - lastScaleSampleAt <= profile.adaptive.staleSampleMs;
            if (finalAdaptiveTail) {
                // Tail flow is liquid expected after the final stop, never an intermediate phase handoff.
                predictedAddedVolume = smoothedOutflow * profile.adaptive.tailSeconds;
            } else if (!profile.adaptive.enabled) {
                predictedAddedVolume = volumetricRateCalculator.getRate() * brewDelay;
            }
            predictedAddedVolume = std::clamp(predictedAddedVolume, 0.0, 8.0);
            volume = currentVolume + predictedAddedVolume;
        }
        float timeInPhase = static_cast<float>(millis() - currentPhaseStarted) / 1000.0f;
        return currentPhase.isFinished(target == ProcessTarget::VOLUMETRIC, volume, timeInPhase, currentFlow, currentPressure,
                                       waterPumped - phaseStartedPumped, profile.type, profile.dose);
    }

    bool isCurrentPhaseFinished() { return currentPhaseExitReason() != PhaseExitReason::NONE; }

    bool isUtility() const { return profile.utility; }

    double getBrewVolume() const { return profile.getTotalVolume(); }

    double getNewDelayTime() {
        double newDelay = brewDelay + volumetricRateCalculator.getOvershootAdjustMillis(getBrewVolume(), currentVolume);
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
        const float base = startVal + (endVal - startVal) * a;
        if (isAdaptivePumpPaused())
            return 0.0f;
        if (adaptiveRecoveryActive)
            return std::min(base, adaptiveRecoveryFlow);
        if (!profile.adaptive.enabled || !hasFirstDrop || currentPhase.pumpAdvanced.target != PumpTarget::PUMP_TARGET_FLOW ||
            currentPhase.adaptive.targetOutflow <= 0.0f || profile.adaptive.maxFlowCorrection <= 0.0f ||
            (profile.adaptive.staleSampleMs > 0 && millis() - lastScaleSampleAt > profile.adaptive.staleSampleMs))
            return base;
        return std::max(0.0f, std::min(base + profile.adaptive.maxFlowCorrection, base + adaptiveFlowCorrection));
    }

    float getTemperature() const {
        const float current = currentPhase.temperature > 0.0f ? currentPhase.temperature : profile.temperature;
        if (!profile.adaptive.enabled || !profile.adaptive.interpolateTemperature || !hasPreviousPhaseTemperature)
            return current;
        return previousPhaseTemperature + (current - previousPhaseTemperature) * transitionAlpha();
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
                previousPhaseTemperature = currentPhase.temperature > 0.0f ? currentPhase.temperature : profile.temperature;
                hasPreviousPhaseTemperature = true;
                phaseStartVolume = currentVolume;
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
    float lastScaleWeight = 0.0f;
    float scaleBaselineWeight = 0.0f;
    float scaleGainOffset = 0.0f;

    float getBasePumpFlow() const {
        if (!isAdvancedPump())
            return 0.0f;
        return phaseStartFlow + (effectiveFlow - phaseStartFlow) * transitionAlpha();
    }

    bool adaptivePhaseConditionReached() {
        if (!profile.adaptive.enabled || !hasFirstDrop ||
            (currentPhase.adaptive.outflowBelow <= 0.0f && currentPhase.adaptive.pressureBelow < 0.0f &&
             currentPhase.adaptive.minRetentionMl < 0.0f && currentPhase.adaptive.maxRetentionMl < 0.0f))
            return false;
        if (profile.adaptive.staleSampleMs > 0 &&
            (lastScaleSampleAt == 0 || millis() - lastScaleSampleAt > profile.adaptive.staleSampleMs)) {
            adaptiveConditionSince = 0;
            return false;
        }
        const float phaseTime = static_cast<float>(millis() - currentPhaseStarted) / 1000.0f;
        if (phaseTime < currentPhase.adaptive.minimumDuration)
            return false;
        bool reached = true;
        if (currentPhase.adaptive.outflowBelow > 0.0f)
            reached = reached && smoothedOutflow <= currentPhase.adaptive.outflowBelow;
        if (currentPhase.adaptive.pressureBelow >= 0.0f)
            reached = reached && currentPressure <= currentPhase.adaptive.pressureBelow;
        const float retention = getEstimatedRetention();
        if (currentPhase.adaptive.minRetentionMl >= 0.0f)
            reached = reached && retention >= currentPhase.adaptive.minRetentionMl;
        if (currentPhase.adaptive.maxRetentionMl >= 0.0f)
            reached = reached && retention <= currentPhase.adaptive.maxRetentionMl;
        const unsigned long now = millis();
        if (!reached) {
            adaptiveConditionSince = 0;
            return false;
        }
        if (adaptiveConditionSince == 0)
            adaptiveConditionSince = now;
        const unsigned long hold = static_cast<unsigned long>(std::max(0.0f, currentPhase.adaptive.holdDuration) * 1000.0f);
        return now - adaptiveConditionSince >= std::max<unsigned long>(hold, currentPhase.adaptive.debounceMs);
    }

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
        adaptiveConditionSince = 0;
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
            startValue = std::max(0.0, currentVolume - phaseStartVolume);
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
