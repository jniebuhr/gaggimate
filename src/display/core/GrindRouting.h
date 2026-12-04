#ifndef GRINDROUTING_H
#define GRINDROUTING_H

#include <GrindProgress.h>
#include <cmath>
#include <cstdint>
#include <string>

// Pure decisions of the grind paths, kept free of Arduino/FreeRTOS so they run in a host test (test_grind_routing).
// Grind by weight (a grinder with its own scale, e.g. jaapp-gbw) only ever concerns the grind screen and the web grind
// card; brew-by-weight and Controller::isVolumetricAvailable() never see it.

enum class GrindRoute {
    TIME,            // GaggiMate runs its own grind relay for a duration
    SCALE,           // GaggiMate runs its relay and stops it on the weight of a Bluetooth scale
    GRIND_BY_WEIGHT, // the grinder runs to the target on its own scale; GaggiMate drives no relay
};

// Whether GaggiMate itself can switch a grinder (smart-grind plug or the alt relay set to grind).
inline bool grindRelayAvailable(bool smartGrindActive, bool dualBoiler, bool altRelayIsGrind) {
    return smartGrindActive || (!dualBoiler && altRelayIsGrind);
}

// The weight mode in force: the user's choice, or forced when a grinder that weighs on its own is the only way to grind
// (a timed grind would energise nothing).
inline bool effectiveGrindWeightMode(bool weightTarget, bool grindByWeightAvailable, bool relayAvailable) {
    return weightTarget || (grindByWeightAvailable && !relayAvailable);
}

// Grind by weight is the default when the grinder connects: true only on the edge "not available -> available" while the
// stored choice is still time (so a settings write, which persists to flash, happens only when the value changes).
inline bool shouldDefaultToWeightMode(bool wasAvailable, bool nowAvailable, bool currentWeightTarget) {
    return !wasAvailable && nowAvailable && !currentWeightTarget;
}

// Grind by weight wins over a scale; without a weight mode or without any weight source the grind is timed.
inline GrindRoute chooseGrindRoute(bool weightMode, bool grindByWeightAvailable, bool scaleHealthy) {
    if (!weightMode) {
        return GrindRoute::TIME;
    }
    if (grindByWeightAvailable) {
        return GrindRoute::GRIND_BY_WEIGHT;
    }
    return scaleHealthy ? GrindRoute::SCALE : GrindRoute::TIME;
}

// Whether the grind screen / web grind card may offer the weight mode. `volumetricAvailable` is the existing scale rule.
inline bool isGrindWeightAvailable(bool grindByWeightAvailable, bool volumetricAvailable) {
    return grindByWeightAvailable || volumetricAvailable;
}

// A target is accepted when it rounds to a tenth inside the grinder's dose range (the same rule as the driver).
inline bool isGrindTargetInRange(float grams, float minGrams, float maxGrams) {
    if (!std::isfinite(grams) || !(maxGrams > 0.0f)) {
        return false;
    }
    const long tenths = std::lround(static_cast<double>(grams) * 10.0);
    return tenths >= std::lround(static_cast<double>(minGrams) * 10.0) &&
           tenths <= std::lround(static_cast<double>(maxGrams) * 10.0);
}

// The grind target a selected profile asks for, or a negative value for "leave the target unchanged". Only a connected
// grind-by-weight grinder takes it, and only a dose (> 0) inside the grinder's range (so scale/time users see no change).
inline float grindTargetFromProfile(float dose, bool grindByWeightAvailable, float minGrams, float maxGrams) {
    if (!grindByWeightAvailable || !std::isfinite(dose) || !(dose > 0.0f)) {
        return -1.0f;
    }
    return isGrindTargetInRange(dose, minGrams, maxGrams) ? dose : -1.0f;
}

// Why a start must not even be sent, or an empty string. The grinder may be grinding already (physical start) or
// reports why it would refuse; a stop for a refused start must never hit a grind that was not ours.
inline std::string grindStartBlockReason(const GrindProgress &progress) {
    if (progress.leadIn || progress.state == GrinderState::GRINDING) {
        return "BUSY";
    }
    return progress.blocked;
}

// Follows one grind that a grinder runs on its own scale, from the start request to its end.
class GbwGrindTracker {
  public:
    enum class Phase { STARTING, LEAD_IN, GRINDING, ENDED };
    enum class End { NONE, DONE, STOPPED, START_REFUSED, START_TIMEOUT, LINK_LOST };

    // The grinder reports nothing for this long after the request (answer timeout + lead-in + margin): the start is lost.
    static constexpr uint32_t START_WAIT_MS = 12000;
    // After the grinder left the grind the result may still arrive; do not wait longer than this for it.
    static constexpr uint32_t RESULT_WAIT_MS = 1500;

    // baselineResultSeq: sequence of the last result seen before this grind (0 = none), so an old result is not ours.
    GbwGrindTracker(float target, uint32_t baselineResultSeq, uint32_t now)
        : target(target), baselineSeq(baselineResultSeq), startedAt(now) {}

    // Feeds the grinder's progress. `available` is false when the link or the capability is gone.
    // Returns true when the caller should send a stop to the grinder, because it may have taken a start that was lost.
    bool update(uint32_t now, bool available, const GrindProgress &progress) {
        if (phase_ == Phase::ENDED) {
            captureResult(progress);
            return false;
        }
        if (progress.weightValid) {
            weight_ = progress.weight;
            weightKnown = true;
        }
        if (!progress.startError.empty()) {
            error_ = progress.startError;
            end(End::START_REFUSED, now);
            // An unanswered start (TIMEOUT, SEND_FAILED) may still have been taken: stop it. A refusal means no grind of ours.
            return error_ == "TIMEOUT" || error_ == "SEND_FAILED";
        }
        if (!available) {
            end(End::LINK_LOST, now);
            return false;
        }
        const bool resultNew = progress.hasResult && progress.result.seq > baselineSeq;
        if (progress.leadIn) {
            sawActivity = true;
            phase_ = Phase::LEAD_IN;
            return false;
        }
        if (progress.state == GrinderState::GRINDING) {
            sawActivity = true;
            grindingSeen_ = true;
            phase_ = Phase::GRINDING;
            return false;
        }
        if (sawActivity || resultNew) {
            end(End::DONE, now);
            captureResult(progress);
            return false;
        }
        if (now - startedAt >= START_WAIT_MS) {
            end(End::START_TIMEOUT, now);
            return true;
        }
        return false;
    }

    // The user stopped the grind (or the controller ended the process): the grinder is told separately.
    void stop(uint32_t now) {
        if (phase_ != Phase::ENDED) {
            end(End::STOPPED, now);
        }
    }

    bool isActive() const { return phase_ != Phase::ENDED; }
    // The grinder reported GRINDING at some point (the lead-in alone does not count).
    bool grindingSeen() const { return grindingSeen_; }
    // Result window over: nothing more to learn from the grinder.
    bool isComplete(uint32_t now) const {
        return phase_ == Phase::ENDED && (hasResult_ || end_ != End::DONE || now - endedAt >= RESULT_WAIT_MS);
    }
    Phase phase() const { return phase_; }
    End endReason() const { return end_; }
    const std::string &error() const { return error_; }
    float targetWeight() const { return target; }
    bool hasWeight() const { return weightKnown; }
    // Live weight while grinding, the settled weight once the result is in.
    float weight() const { return hasResult_ ? result_.finalWeight : weight_; }
    bool hasResult() const { return hasResult_; }
    const GrindResult &result() const { return result_; }
    uint32_t startTime() const { return startedAt; }
    uint32_t endTime() const { return endedAt; }

  private:
    void end(End reason, uint32_t now) {
        phase_ = Phase::ENDED;
        end_ = reason;
        endedAt = now;
    }
    void captureResult(const GrindProgress &progress) {
        if (!hasResult_ && progress.hasResult && progress.result.seq > baselineSeq) {
            result_ = progress.result;
            hasResult_ = true;
        }
    }

    float target;
    uint32_t baselineSeq;
    uint32_t startedAt;
    uint32_t endedAt = 0;
    Phase phase_ = Phase::STARTING;
    End end_ = End::NONE;
    bool sawActivity = false;
    bool grindingSeen_ = false;
    bool weightKnown = false;
    float weight_ = 0.0f;
    bool hasResult_ = false;
    GrindResult result_;
    std::string error_;
};

#endif // GRINDROUTING_H
