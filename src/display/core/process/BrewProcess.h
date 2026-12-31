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
    unsigned long lastGainAt = 0;
    float adaptiveFlowCorrection = 0.0f;
    unsigned long lastScaleSampleAt = 0;
    float phaseStartGain = 0.0f;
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
        // Resolve the recipe once, after any dose or yield adjustment on the display.
        if (profile.adaptive.enabled && target == ProcessTarget::VOLUMETRIC)
            targetWeight = profile.getTotalVolume();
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
        if (profile.adaptive.enabled && (!std::isfinite(waterPumped) || waterPumped < this->waterPumped)) {
            // Losing the cumulative counter invalidates both the volume cap and the drain budget.
            adaptiveShotCapped = true;
            return;
        }
        this->waterPumped = waterPumped;
        updateAdaptivePauseState();
    }

    // Called only for accepted physical scale samples, never from the 100 ms
    // service loop. The first sample establishes a baseline; tare/backward or
    // implausible jumps reset the rate estimate instead of driving the pump.
    void updateScaleSample(unsigned long timestamp, float weight) {
        if (!profile.adaptive.enabled)
            return;
        if (!std::isfinite(weight) || weight < 0.0f || weight > 5000.0f) {
            hasScaleBaseline = false;
            resetFeedback();
            return;
        }
        const unsigned long elapsed = timestamp - lastScaleSampleAt;
        const float delta = weight - lastScaleWeight;
        if (!hasScaleBaseline || delta < -0.2f || delta > 20.0f || elapsed > profile.adaptive.staleSampleMs) {
            // Never charge a tare, reconnect jump or stale interval as drainage.
            scaleGainOffset = relativeScaleGain;
            lastScaleWeight = scaleBaselineWeight = weight;
            lastScaleSampleAt = timestamp;
            hasScaleBaseline = true;
            resetFeedback();
            updateAdaptivePauseState();
            return;
        }
        // Accumulate high-rate updates instead of moving the baseline on every sample.
        if (elapsed < 50)
            return;
        lastScaleWeight = weight;
        lastScaleSampleAt = timestamp;
        relativeScaleGain = scaleGainOffset + std::max(0.0f, weight - scaleBaselineWeight);
        if (delta > 0)
            lastGainAt = timestamp;
        const float measured = std::max(0.0f, delta) * 1000.0f / static_cast<float>(elapsed); // g/s ~= ml/s
        smoothedOutflow = smoothedOutflow * 0.65f + measured * 0.35f;
        // An exponential filter never reaches exact zero. Positive requests,
        // however small, may still engage a machine's minimum pump power.
        if (profile.adaptive.drainLimited && timestamp - lastGainAt >= 1500)
            smoothedOutflow = 0;
        if (relativeScaleGain >= 0.4f)
            hasFirstDrop = true;
        updateAdaptivePauseState();

        if (adaptivePumpPaused)
            return;
        const auto &settings = profile.adaptive;
        const float dt = std::min(1.0f, static_cast<float>(elapsed) / 1000.0f);
        const float slew = settings.correctionSlewPerSecond > 0 ? settings.correctionSlewPerSecond : 0.2f;
        const float base = getBasePumpFlow();
        if (usesFlowLimit()) {
            // Downward limits take effect immediately. Rate-limit each rise from
            // the last allowed request, including the first sample after a pause.
            adaptiveRecoveryFlow = std::min(limitedFlow(base), adaptiveRecoveryFlow + slew * dt);
            adaptiveRecoveryActive = true;
            adaptiveFlowCorrection = 0;
            return;
        }
        if (!hasFirstDrop || currentPhase.pumpIsSimple || currentPhase.pumpAdvanced.target != PumpTarget::PUMP_TARGET_FLOW ||
            currentPhase.adaptive.targetOutflow <= 0.0f || settings.maxFlowCorrection <= 0.0f ||
            settings.correctionSlewPerSecond <= 0.0f || base <= 0.0f) {
            adaptiveFlowCorrection = 0.0f;
        } else {
            const float error = currentPhase.adaptive.targetOutflow - smoothedOutflow;
            const float desired = std::clamp(error * 0.20f, -settings.maxFlowCorrection, settings.maxFlowCorrection);
            const float maxStep = settings.correctionSlewPerSecond * dt;
            adaptiveFlowCorrection += std::clamp(desired - adaptiveFlowCorrection, -maxStep, maxStep);
        }
        if (adaptiveRecoveryActive) {
            const float demand = std::clamp(base + adaptiveFlowCorrection, 0.0f, 15.0f);
            adaptiveRecoveryFlow = std::min(demand, adaptiveRecoveryFlow + slew * dt);
            if (adaptiveRecoveryFlow >= demand && demand > 0)
                adaptiveRecoveryActive = false;
        }
    }

    float getEstimatedRetention() const {
        const float pumped = std::max(0.0f, waterPumped - shotStartedPumped);
        return std::max(0.0f, pumped - relativeScaleGain); // ml ~= g
    }

    void updateAdaptivePauseState() {
        const auto &settings = profile.adaptive;
        if (!settings.enabled || settings.pauseRetentionMl <= settings.resumeRetentionMl)
            return;
        // The retention latch is independent of scale freshness. Reconnecting
        // inside the hysteresis band must not release a previous high-water pause.
        const float retention = getEstimatedRetention();
        if (!adaptivePumpPaused && retention >= settings.pauseRetentionMl) {
            adaptivePumpPaused = true;
            adaptiveFlowCorrection = 0.0f;
            adaptiveRecoveryActive = true;
            adaptiveRecoveryFlow = 0.0f;
        } else if (adaptivePumpPaused && retention <= settings.resumeRetentionMl) {
            adaptivePumpPaused = false;
        }
    }

    bool isAdaptivePumpPaused() const {
        if (!profile.adaptive.enabled)
            return false;
        if (profile.adaptive.targetShotSeconds > 0 && (!(targetWeight > 0) || currentVolume >= targetWeight))
            return true;
        if (shotLimitReached())
            return true;
        if (!hasScaleBaseline || profile.adaptive.staleSampleMs == 0 || lastScaleSampleAt == 0 ||
            millis() - lastScaleSampleAt > profile.adaptive.staleSampleMs)
            return true;
        return adaptivePumpPaused;
    }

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
        if (profile.adaptive.enabled && shotLimitReached()) {
            adaptiveShotCapped = true;
            return PhaseExitReason::SAFETY;
        }
        // An unusually fast puck may reach the final yield before the last phase.
        // Never advance to another pumping phase once that weight is in the cup.
        if (profile.adaptive.enabled && profile.adaptive.targetShotSeconds > 0 && targetWeight > 0 &&
            currentVolume >= targetWeight) {
            adaptiveShotCapped = true;
            return profile.phases.back().hasRatioTarget() ? PhaseExitReason::TARGET_RATIO : PhaseExitReason::TARGET_VOLUMETRIC;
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
        const float limit = startVal + (endVal - startVal) * a;
        if (!profile.adaptive.enabled || currentPhase.program.pressureLimit.empty())
            return limit;
        const float value = currentPhase.program.pressureLimit.evaluate(programInputs(), limit);
        return std::isfinite(value) ? std::clamp(value, 0.0f, std::max(0.0f, limit)) : 0.0f;
    }

    float getPumpFlow() const {
        if (!isAdvancedPump())
            return 0.0f;
        const float base = getBasePumpFlow();
        if (!profile.adaptive.enabled)
            return base;
        // Zero pressure is "unlimited" to the low-level pump: a computed
        // zero limit must instead inhibit the command.
        if (isAdaptivePumpPaused() || effectiveFlow <= 0 || base <= 0 || getPumpPressure() <= 0)
            return 0.0f;
        if (usesFlowLimit())
            return std::min(adaptiveRecoveryFlow, limitedFlow(base));
        const float demand = std::clamp(base + adaptiveFlowCorrection, 0.0f, 15.0f);
        return adaptiveRecoveryActive ? std::min(demand, adaptiveRecoveryFlow) : demand;
    }

    float getTemperature() const {
        const float base = baseTemperature();
        if (!profile.adaptive.enabled || currentPhase.program.temperature.empty())
            return base;
        const float value = currentPhase.program.temperature.evaluate(programInputs(), base);
        return std::isfinite(value) ? std::clamp(value, 0.0f, std::clamp(base, 0.0f, 150.0f)) : 0.0f;
    }

    void progress() override {
        // Progress should be called around every 100ms, as defined in PROGRESS_INTERVAL, while the Process is active
        PhaseExitReason reason;
        while ((reason = currentPhaseExitReason()) != PhaseExitReason::NONE && processPhase == ProcessPhase::RUNNING) {
            previousPhaseFinished = millis();
            lastExitReason = reason; // record why this phase ended for the shot history transition
            releaseRequested = false;
            if (!adaptiveShotCapped && phaseIndex + 1 < profile.phases.size()) {
                const float previousFlow = profile.adaptive.enabled ? getPumpFlow() : 0.0f;
                phaseStartedPumped = waterPumped;
                phaseIndex++;
                Phase nextPhase = profile.phases.at(phaseIndex);
                previousPhaseTemperature = currentPhase.temperature > 0.0f ? currentPhase.temperature : profile.temperature;
                hasPreviousPhaseTemperature = true;
                phaseStartVolume = currentVolume;
                phaseStartGain = relativeScaleGain;
                phaseStartPressure = nextPhase.transition.adaptive ? currentPressure : getPumpPressure();
                phaseStartFlow =
                    nextPhase.transition.adaptive ? currentFlow : (profile.adaptive.enabled ? previousFlow : getPumpFlow());
                if (profile.adaptive.enabled) {
                    adaptiveFlowCorrection = 0;
                    adaptiveRecoveryFlow = std::max(0.0f, previousFlow);
                    adaptiveRecoveryActive = true;
                }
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
    float targetWeight = 0.0f;
    float lastScaleWeight = 0.0f;
    float scaleBaselineWeight = 0.0f;
    float scaleGainOffset = 0.0f;

    bool shotLimitReached() const {
        const auto &a = profile.adaptive;
        return adaptiveShotCapped || (a.pausePumpedMl > 0 && waterPumped - shotStartedPumped >= a.pausePumpedMl) ||
               (a.maxShotSeconds > 0 && millis() - processStarted >= a.maxShotSeconds * 1000UL);
    }

    void resetFeedback() {
        smoothedOutflow = adaptiveFlowCorrection = adaptiveRecoveryFlow = 0;
        adaptiveRecoveryActive = true;
        adaptiveConditionSince = 0;
        hasFirstDrop = false;
        lastGainAt = 0;
    }

    float baseTemperature() const {
        const float current = currentPhase.temperature > 0.0f ? currentPhase.temperature : profile.temperature;
        if (!profile.adaptive.enabled || !profile.adaptive.interpolateTemperature || !hasPreviousPhaseTemperature)
            return current;
        return previousPhaseTemperature + (current - previousPhaseTemperature) * transitionAlpha();
    }

    brew_program::Inputs programInputs() const {
        const unsigned long now = millis();
        return {getBasePumpFlow(),
                effectivePressure,
                baseTemperature(),
                smoothedOutflow,
                currentFlow,
                currentPressure,
                relativeScaleGain,
                waterPumped - shotStartedPumped,
                getEstimatedRetention(),
                relativeScaleGain - phaseStartGain,
                waterPumped - phaseStartedPumped,
                (now - currentPhaseStarted) / 1000.0f,
                (now - processStarted) / 1000.0f,
                hasFirstDrop ? 1.0f : 0.0f,
                targetWeight,
                profile.adaptive.targetShotSeconds};
    }

    bool timedBrew() const { return profile.adaptive.targetShotSeconds > 0 && currentPhase.phase == PhaseType::PHASE_TYPE_BREW; }

    bool usesFlowLimit() const { return timedBrew() || profile.adaptive.drainLimited || !currentPhase.program.flow.empty(); }

    float limitedFlow(float base) const {
        if (base <= 0 || effectiveFlow <= 0 || getPumpPressure() <= 0)
            return 0;
        const float requested = currentPhase.program.flow.evaluate(programInputs(), base);
        if (!std::isfinite(requested))
            return 0;
        float limit = std::clamp(requested, 0.0f, base);
        if (timedBrew() && hasFirstDrop) {
            // Pair the scale reading with its own timestamp. The clock runs through
            // preinfusion and pauses. The normal weight stop alone predicts the tail.
            const float grams = targetWeight - lastScaleWeight;
            if (grams <= 0)
                return 0;
            const float seconds = profile.adaptive.targetShotSeconds - (lastScaleSampleAt - processStarted) / 1000.0f;
            // A missed goal releases the limit through the usual upward slew.
            if (seconds > 0)
                limit = std::min(limit, grams / std::max(seconds, 0.1f));
        }
        if (profile.adaptive.drainLimited && hasFirstDrop) {
            if (smoothedOutflow <= 0.0f)
                return 0;
            // Spend only the remaining soft budget over the next five seconds.
            // Once full, match drainage rather than increasing the pump to chase it.
            const float budget = std::max(0.0f, profile.adaptive.resumeRetentionMl - getEstimatedRetention());
            limit = std::min(limit, smoothedOutflow + budget / 5.0f);
        }
        return limit;
    }

    float getBasePumpFlow() const {
        if (!isAdvancedPump())
            return 0.0f;
        return phaseStartFlow + (effectiveFlow - phaseStartFlow) * transitionAlpha();
    }

    bool adaptivePhaseConditionReached() {
        if (!profile.adaptive.enabled || !hasScaleBaseline || (currentPhase.adaptive.outflowBelow > 0 && !hasFirstDrop) ||
            (currentPhase.program.exitWhen.empty() && currentPhase.adaptive.outflowBelow <= 0.0f &&
             currentPhase.adaptive.pressureBelow < 0.0f && currentPhase.adaptive.minRetentionMl < 0.0f &&
             currentPhase.adaptive.maxRetentionMl < 0.0f))
            return false;
        if (profile.adaptive.staleSampleMs > 0 &&
            (lastScaleSampleAt == 0 || millis() - lastScaleSampleAt > profile.adaptive.staleSampleMs)) {
            adaptiveConditionSince = 0;
            return false;
        }
        const float phaseTime = static_cast<float>(millis() - currentPhaseStarted) / 1000.0f;
        if (phaseTime < currentPhase.adaptive.minimumDuration)
            return false;
        const float condition = currentPhase.program.exitWhen.evaluate(programInputs(), 1.0f);
        bool reached = std::isfinite(condition) && condition != 0.0f;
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
