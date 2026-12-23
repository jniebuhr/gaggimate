#ifndef PROFILE_H
#define PROFILE_H

#include "BrewProgram.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <algorithm>
#include <cmath>

enum class TargetType { TARGET_TYPE_VOLUMETRIC, TARGET_TYPE_PRESSURE, TARGET_TYPE_FLOW, TARGET_TYPE_PUMPED, TARGET_TYPE_RATIO };
enum class TargetOperator { LTE, GTE };
enum class PumpTarget {
    PUMP_TARGET_FLOW,
    PUMP_TARGET_PRESSURE,
};
enum class PhaseType { PHASE_TYPE_PREINFUSION, PHASE_TYPE_BREW };
enum class TransitionType { INSTANT, LINEAR, EASE_IN, EASE_OUT, EASE_IN_OUT };
enum class TransitionTarget { TIME, VOLUMETRIC, PUMPED };

// Why a phase ended; persisted as uint8_t in the .slog phase transitions, so values must stay stable.
// NONE (0) doubles as "still running" and as the legacy/unknown value in old shot files.
enum class PhaseExitReason : uint8_t {
    NONE = 0,              // phase not finished (or unknown, e.g. legacy shot files)
    TARGET_VOLUMETRIC = 1, // volumetric target reached
    TARGET_PRESSURE = 2,   // pressure target reached
    TARGET_FLOW = 3,       // flow target reached
    TARGET_PUMPED = 4,     // pumped-water target reached
    DURATION = 5,          // phase duration elapsed
    SAFETY = 6,            // brew safety timeout (set by BrewProcess, not Phase::isFinished)
    ABORTED = 7,           // shot manually stopped before the process finished
    HOLD_RELEASED = 8,     // held phase ended because the button was released (hold-to-flush)
    TARGET_RATIO = 9,      // ratio target reached
};

struct Target {
    TargetType type;
    TargetOperator operator_;
    float value;

    bool isReached(float input) const {
        if (operator_ == TargetOperator::GTE) {
            return input >= value;
        }
        return input <= value;
    }
};

struct PumpAdvanced {
    PumpTarget target; // "pressure" | "flow"
    float pressure;
    float flow;
};

// Opt-in display-side adaptive behavior. Missing JSON fields retain these
// disabled defaults, so existing profiles preserve their original behavior.
struct AdaptiveProfileSettings {
    bool enabled = false;
    bool drainLimited = false;
    float maxFlowCorrection = 0.0f;       // ml/s around the profile's flow target
    float correctionSlewPerSecond = 0.0f; // ml/s correction change per second
    uint16_t staleSampleMs = 0;
    float tailSeconds = 0.0f;
    float pauseRetentionMl = 0.0f;
    float resumeRetentionMl = 0.0f;
    float pausePumpedMl = 0.0f;
    float targetShotSeconds = 0.0f; // Optional time to final cup weight, including preinfusion
    uint16_t maxShotSeconds = 0;
    bool interpolateTemperature = false;
};

struct AdaptivePhaseSettings {
    float targetOutflow = 0.0f;   // g/s; zero disables the condition
    float outflowBelow = 0.0f;    // g/s phase-exit threshold; zero disables it
    float pressureBelow = -1.0f;  // bar phase-exit threshold; negative disables it
    float minRetentionMl = -1.0f; // negative disables the condition
    float maxRetentionMl = -1.0f;
    float minimumDuration = 0.0f;
    float holdDuration = 0.0f;
    uint16_t debounceMs = 0;
    float fallbackDuration = 0.0f;
};

struct Transition {
    TransitionType type;
    TransitionTarget target;
    float duration;
    bool adaptive;
};

struct Phase {
    String name;
    PhaseType phase; // "preinfusion" | "brew"
    int valve;       // 0 or 1
    float duration;
    bool pumpIsSimple;
    int pumpSimple; // Used if pumpIsSimple == true
    float temperature;
    Transition transition;
    PumpAdvanced pumpAdvanced;
    AdaptivePhaseSettings adaptive;
    brew_program::Program program;
    std::vector<Target> targets;

    Phase() = default;
    Phase(const Phase &) = default;
    Phase(Phase &&) noexcept = default;
    Phase &operator=(const Phase &) = default;
    Phase &operator=(Phase &&) noexcept = default;
    ~Phase() = default;

    bool hasRatioTarget() const {
        for (const auto &target : targets) {
            if (target.type == TargetType::TARGET_TYPE_RATIO && target.value > 0.0f) {
                return true;
            }
        }
        return false;
    }

    bool hasVolumetricTarget() const {
        for (const auto &target : targets) {
            if ((target.type == TargetType::TARGET_TYPE_VOLUMETRIC || target.type == TargetType::TARGET_TYPE_RATIO) &&
                target.value > 0.0f) {
                return true;
            }
        }
        return false;
    }

    Target getVolumetricTarget() const {
        for (auto &target : targets) {
            if (target.type == TargetType::TARGET_TYPE_VOLUMETRIC || target.type == TargetType::TARGET_TYPE_RATIO) {
                return target;
            }
        }
        return Target{};
    }

    bool hasPumpedTarget() const {
        for (const auto &target : targets) {
            if (target.type == TargetType::TARGET_TYPE_PUMPED && target.value > 0.0f) {
                return true;
            }
        }
        return false;
    }

    Target getPumpedTarget() const {
        for (auto &target : targets) {
            if (target.type == TargetType::TARGET_TYPE_PUMPED) {
                return target;
            }
        }
        return Target{};
    }

    void adjustDuration(float amount) { duration = std::max(0.5f, duration + amount); }

    void adjustVolumetricTarget(float factor) {
        for (auto &target : targets) {
            if (target.type == TargetType::TARGET_TYPE_VOLUMETRIC) {
                target.value *= factor;
            }
        }
    }

    // Returns the reason the phase finished, or PhaseExitReason::NONE if it is still running.
    PhaseExitReason isFinished(bool enableVolumetric, float volume, float time_in_phase, float current_flow,
                               float current_pressure, float water_pumped, String type, float dose) const {
        bool volumetricTested = false;
        for (const auto &target : targets) {
            switch (target.type) {
            case TargetType::TARGET_TYPE_VOLUMETRIC:
                if (target.value <= 0.0f) {
                    break;
                }
                volumetricTested = enableVolumetric;
                if (enableVolumetric && target.isReached(volume)) {
                    return PhaseExitReason::TARGET_VOLUMETRIC;
                }
                break;
            case TargetType::TARGET_TYPE_RATIO:
                if (target.value <= 0.0f || dose <= 0.0f) {
                    break;
                }
                volumetricTested = enableVolumetric;
                if (enableVolumetric && target.isReached(volume / dose)) {
                    return PhaseExitReason::TARGET_RATIO;
                }
                break;
            case TargetType::TARGET_TYPE_PRESSURE:
                if (target.isReached(current_pressure)) {
                    return PhaseExitReason::TARGET_PRESSURE;
                }
                break;
            case TargetType::TARGET_TYPE_FLOW:
                if (target.isReached(current_flow)) {
                    return PhaseExitReason::TARGET_FLOW;
                }
                break;
            case TargetType::TARGET_TYPE_PUMPED:
                if (target.isReached(water_pumped)) {
                    return PhaseExitReason::TARGET_PUMPED;
                }
                break;
            }
        }
        if (type == "standard" && volumetricTested) {
            return PhaseExitReason::NONE;
        }
        return time_in_phase > duration ? PhaseExitReason::DURATION : PhaseExitReason::NONE;
    }

    void removeVolumetricTarget() {
        std::vector<Target> newTargets;
        for (const auto &target : targets) {
            if (target.type != TargetType::TARGET_TYPE_VOLUMETRIC && target.type != TargetType::TARGET_TYPE_RATIO) {
                newTargets.push_back(target);
            }
        }
        targets = newTargets;
    }
};

struct Profile {
    String id;
    String label;
    String type; // "standard" | "pro"
    String description;
    bool utility = false;
    float temperature;
    float dose = 0;
    bool favorite = false;
    bool selected = false;
    AdaptiveProfileSettings adaptive;
    std::vector<Phase> phases;

    Profile() = default;
    Profile(const Profile &) = default;
    Profile(Profile &&) noexcept = default;
    Profile &operator=(const Profile &) = default;
    Profile &operator=(Profile &&) noexcept = default;
    ~Profile() = default;

    bool isVolumetric() const {
        for (const auto &phase : phases) {
            if (phase.hasVolumetricTarget()) {
                return true;
            }
        }
        return false;
    }

    bool hasRatio() const {
        for (const auto &phase : phases) {
            if (phase.hasRatioTarget()) {
                return true;
            }
        }
        return false;
    }

    unsigned int getPhaseCount() const {
        int brew = 0;
        int preinfusion = 0;
        for (const auto &phase : phases) {
            if (phase.phase == PhaseType::PHASE_TYPE_BREW) {
                brew = 1;
            } else {
                preinfusion = 1;
            }
        }
        return brew + preinfusion;
    }

    float getTotalDuration() const {
        float duration = 0;
        for (const auto &phase : phases) {
            duration += phase.duration;
        }
        return duration;
    }

    float getTotalVolume() const {
        float volume = 0.0;
        for (const auto &phase : phases) {
            if (phase.hasVolumetricTarget()) {
                Target volumetricTarget = phase.getVolumetricTarget();
                if (volumetricTarget.type == TargetType::TARGET_TYPE_VOLUMETRIC) {
                    volume = volumetricTarget.value;
                } else if (volumetricTarget.type == TargetType::TARGET_TYPE_RATIO && dose > 0.0f) {
                    volume = volumetricTarget.value * dose;
                }
            }
        }
        return volume;
    }

    void adjustDuration(float amount) {
        float totalDuration = 0.0f;
        ;
        for (auto &phase : phases) {
            if (phase.phase == PhaseType::PHASE_TYPE_BREW) {
                totalDuration += phase.duration;
            }
        }
        for (auto &phase : phases) {
            if (phase.phase == PhaseType::PHASE_TYPE_BREW) {
                float share = phase.duration / totalDuration;
                phase.adjustDuration(amount * share);
            }
        }
    }

    void adjustVolumetricTarget(float amount) {
        float max = getTotalVolume();
        float adjustedMax = max + amount;
        float adjustment = adjustedMax / max;
        if (dose > 0.0f && hasRatio()) {
            dose = dose * adjustment;
        }
        for (auto &phase : phases) {
            if (phase.hasVolumetricTarget() && phase.phase == PhaseType::PHASE_TYPE_BREW) {
                phase.adjustVolumetricTarget(adjustment);
            }
        }
    }

    void removeVolumetricTarget() {
        adaptive.targetShotSeconds = 0;
        for (auto &phase : phases) {
            if (phase.hasVolumetricTarget()) {
                phase.removeVolumetricTarget();
            }
        }
    }
};

inline bool parseProfile(const JsonObject &obj, Profile &profile) {
    const auto validAdaptiveNumber = [](JsonVariant value) {
        return value.isNull() || value.is<float>() || value.is<int>() || value.is<unsigned int>();
    };
    // Reject profiles missing the structural fields the rest of the system
    // assumes are present. Without this, a truncated/corrupted JSON loads as
    // a Profile with empty strings and zero floats — the UI shows a broken
    // entry and the brew loop runs against garbage data.
    const char *idStr = obj["id"].is<const char *>() ? obj["id"].as<const char *>() : "(no-id)";
    if (obj.isNull()) {
        ESP_LOGW("parseProfile", "Profile rejected: JSON root is null");
        return false;
    }
    if (!obj["label"].is<const char *>()) {
        ESP_LOGW("parseProfile", "Profile %s rejected: 'label' missing or not a string", idStr);
        return false;
    }
    if (!obj["type"].is<const char *>()) {
        ESP_LOGW("parseProfile", "Profile %s rejected: 'type' missing or not a string", idStr);
        return false;
    }
    if (!obj["phases"].is<JsonArray>()) {
        ESP_LOGW("parseProfile", "Profile %s rejected: 'phases' missing or not an array", idStr);
        return false;
    }
    if (obj["id"].is<String>())
        profile.id = obj["id"].as<String>();
    profile.label = obj["label"].as<String>();
    profile.type = obj["type"].as<String>();
    profile.description = obj["description"].as<String>();
    profile.temperature = obj["temperature"].as<float>();
    profile.dose = obj["dose"].as<float>();
    profile.favorite = obj["favorite"] | false;
    profile.selected = obj["selected"] | false;
    profile.utility = obj["utility"] | false;

    if (obj["adaptive"].is<JsonObject>()) {
        JsonObject adaptive = obj["adaptive"].as<JsonObject>();
        const char *numericFields[] = {"maxFlowCorrection", "correctionSlewPerSecond", "staleSampleMs", "tailSeconds",
                                       "pauseRetentionMl",  "resumeRetentionMl",       "pausePumpedMl", "maxShotSeconds"};
        for (const char *field : numericFields)
            if (!validAdaptiveNumber(adaptive[field]))
                return false;
        if (adaptive["mode"].is<JsonVariant>() && adaptive["mode"] != "track" && adaptive["mode"] != "drain")
            return false;
        profile.adaptive.drainLimited = adaptive["mode"] == "drain";
        profile.adaptive.enabled = adaptive["enabled"] | false;
        for (const char *field : {"staleSampleMs", "maxShotSeconds"})
            if (adaptive[field].is<JsonVariant>() && !adaptive[field].is<unsigned int>())
                return false;
        if (!adaptive["enabled"].isNull() && !adaptive["enabled"].is<bool>())
            return false;
        profile.adaptive.maxFlowCorrection = adaptive["maxFlowCorrection"] | 0.0f;
        profile.adaptive.correctionSlewPerSecond = adaptive["correctionSlewPerSecond"] | 0.0f;
        const unsigned long staleSampleMs = adaptive["staleSampleMs"] | (profile.adaptive.enabled ? 1500UL : 0UL);
        if (staleSampleMs > 5000)
            return false;
        profile.adaptive.staleSampleMs = static_cast<uint16_t>(staleSampleMs);
        profile.adaptive.tailSeconds = adaptive["tailSeconds"] | 0.0f;
        profile.adaptive.pauseRetentionMl = adaptive["pauseRetentionMl"] | 0.0f;
        profile.adaptive.resumeRetentionMl = adaptive["resumeRetentionMl"] | 0.0f;
        profile.adaptive.pausePumpedMl = adaptive["pausePumpedMl"] | (profile.adaptive.enabled ? 120.0f : 0.0f);
        const unsigned long maxShotSeconds = adaptive["maxShotSeconds"] | (profile.adaptive.enabled ? 45UL : 0UL);
        if (maxShotSeconds > 600)
            return false;
        profile.adaptive.maxShotSeconds = static_cast<uint16_t>(maxShotSeconds);
        if (adaptive["targetShotSeconds"].is<JsonVariant>() && !adaptive["targetShotSeconds"].is<float>())
            return false;
        profile.adaptive.targetShotSeconds = adaptive["targetShotSeconds"] | 0.0f;
        profile.adaptive.interpolateTemperature = adaptive["interpolateTemperature"] | false;
        const auto &a = profile.adaptive;
        if (!std::isfinite(a.targetShotSeconds) || a.targetShotSeconds < 0 || a.targetShotSeconds >= 600 ||
            (a.enabled && a.targetShotSeconds > 0 && (a.drainLimited || a.targetShotSeconds >= a.maxShotSeconds)))
            return false;
        if (a.enabled && (a.drainLimited || a.pauseRetentionMl > 0 || a.resumeRetentionMl > 0) &&
            a.pauseRetentionMl <= a.resumeRetentionMl)
            return false;
        if (!std::isfinite(profile.adaptive.maxFlowCorrection) || profile.adaptive.maxFlowCorrection < 0 ||
            profile.adaptive.maxFlowCorrection > 2 || !std::isfinite(profile.adaptive.correctionSlewPerSecond) ||
            profile.adaptive.correctionSlewPerSecond < 0 || profile.adaptive.correctionSlewPerSecond > 1 ||
            !std::isfinite(profile.adaptive.tailSeconds) || profile.adaptive.tailSeconds < 0 ||
            profile.adaptive.tailSeconds > 3 || !std::isfinite(profile.adaptive.pauseRetentionMl) ||
            profile.adaptive.pauseRetentionMl < 0 || profile.adaptive.pauseRetentionMl > 100 ||
            !std::isfinite(profile.adaptive.resumeRetentionMl) || profile.adaptive.resumeRetentionMl < 0 ||
            profile.adaptive.resumeRetentionMl > 100 || !std::isfinite(profile.adaptive.pausePumpedMl) ||
            profile.adaptive.pausePumpedMl < 0 || profile.adaptive.pausePumpedMl > 500 ||
            (profile.adaptive.enabled && (profile.adaptive.pausePumpedMl <= 0 || profile.adaptive.maxShotSeconds == 0)) ||
            profile.adaptive.staleSampleMs > 5000 || (profile.adaptive.enabled && profile.adaptive.staleSampleMs < 500) ||
            profile.adaptive.maxShotSeconds > 600)
            return false;
    }
    if (!obj["adaptive"].isNull() && !obj["adaptive"].is<JsonObject>())
        return false;

    auto phasesArray = obj["phases"].as<JsonArray>();
    for (JsonObject p : phasesArray) {
        Phase phase{};
        if (p["program"].is<JsonVariant>() && !phase.program.parse(p["program"].as<JsonObjectConst>()))
            return false;
        phase.name = p["name"].as<String>();
        phase.phase = p["phase"].as<String>() == "preinfusion" ? PhaseType::PHASE_TYPE_PREINFUSION : PhaseType::PHASE_TYPE_BREW;
        phase.valve = p["valve"].as<int>();
        phase.duration = p["duration"].as<float>();
        if (p["adaptive"].is<JsonObject>()) {
            JsonObject adaptive = p["adaptive"].as<JsonObject>();
            const char *numericFields[] = {"targetOutflow",  "outflowBelow",   "pressureBelow",
                                           "minRetentionMl", "maxRetentionMl", "minimumDuration",
                                           "holdDuration",   "debounceMs",     "fallbackDuration"};
            for (const char *field : numericFields)
                if (!validAdaptiveNumber(adaptive[field]))
                    return false;
            phase.adaptive.targetOutflow = adaptive["targetOutflow"] | 0.0f;
            phase.adaptive.outflowBelow = adaptive["outflowBelow"] | 0.0f;
            phase.adaptive.pressureBelow = adaptive["pressureBelow"] | -1.0f;
            phase.adaptive.minRetentionMl = adaptive["minRetentionMl"] | -1.0f;
            phase.adaptive.maxRetentionMl = adaptive["maxRetentionMl"] | -1.0f;
            phase.adaptive.minimumDuration = adaptive["minimumDuration"] | 0.0f;
            phase.adaptive.holdDuration = adaptive["holdDuration"] | 0.0f;
            phase.adaptive.debounceMs = adaptive["debounceMs"] | 0;
            phase.adaptive.fallbackDuration = adaptive["fallbackDuration"] | 0.0f;
            if (!std::isfinite(phase.adaptive.targetOutflow) || phase.adaptive.targetOutflow < 0 ||
                phase.adaptive.targetOutflow > 10 || !std::isfinite(phase.adaptive.outflowBelow) ||
                phase.adaptive.outflowBelow < 0 || phase.adaptive.outflowBelow > 10 ||
                !std::isfinite(phase.adaptive.pressureBelow) || phase.adaptive.pressureBelow < -1 ||
                phase.adaptive.pressureBelow > 16 || !std::isfinite(phase.adaptive.minRetentionMl) ||
                phase.adaptive.minRetentionMl < -1 || phase.adaptive.minRetentionMl > 100 ||
                !std::isfinite(phase.adaptive.maxRetentionMl) || phase.adaptive.maxRetentionMl < -1 ||
                phase.adaptive.maxRetentionMl > 100 || !std::isfinite(phase.adaptive.minimumDuration) ||
                phase.adaptive.minimumDuration < 0 || phase.adaptive.minimumDuration > 120 ||
                !std::isfinite(phase.adaptive.holdDuration) || phase.adaptive.holdDuration < 0 ||
                phase.adaptive.holdDuration > 30 || !std::isfinite(phase.adaptive.fallbackDuration) ||
                phase.adaptive.fallbackDuration < 0 || phase.adaptive.fallbackDuration > 300 || phase.adaptive.debounceMs > 10000)
                return false;
        }
        if (!p["adaptive"].isNull() && !p["adaptive"].is<JsonObject>())
            return false;
        if (p["temperature"].is<float>()) {
            phase.temperature = p["temperature"].as<float>();
        } else {
            phase.temperature = 0.0f;
        }

        if (p["pump"].is<int>()) {
            phase.pumpIsSimple = true;
            phase.pumpSimple = p["pump"].as<int>();
        } else {
            phase.pumpIsSimple = false;
            auto pump = p["pump"].as<JsonObject>();
            if (profile.adaptive.enabled &&
                (pump["target"] != "flow" || !pump["pressure"].is<float>() || !pump["flow"].is<float>()))
                return false;
            phase.pumpAdvanced.target =
                pump["target"].as<String>() == "pressure" ? PumpTarget::PUMP_TARGET_PRESSURE : PumpTarget::PUMP_TARGET_FLOW;
            phase.pumpAdvanced.pressure = pump["pressure"].as<float>();
            phase.pumpAdvanced.flow = pump["flow"].as<float>();
        }

        if (p["transition"].is<JsonObject>()) {
            auto transition = p["transition"].as<JsonObject>();
            phase.transition = Transition{};
            String type = transition["type"].as<String>();
            if (type == "ease-in-out") {
                phase.transition.type = TransitionType::EASE_IN_OUT;
            } else if (type == "linear") {
                phase.transition.type = TransitionType::LINEAR;
            } else if (type == "ease-in") {
                phase.transition.type = TransitionType::EASE_IN;
            } else if (type == "ease-out") {
                phase.transition.type = TransitionType::EASE_OUT;
            } else {
                phase.transition.type = TransitionType::INSTANT;
            }
            String target = transition["target"].as<String>();
            if (target == "volumetric") {
                phase.transition.target = TransitionTarget::VOLUMETRIC;
            } else if (target == "pumped") {
                phase.transition.target = TransitionTarget::PUMPED;
            } else {
                phase.transition.target = TransitionTarget::TIME;
            }
            phase.transition.duration = transition["duration"].as<float>();
            phase.transition.adaptive = transition["adaptive"].as<bool>();
        } else {
            phase.transition = Transition{
                .type = TransitionType::INSTANT,
                .target = TransitionTarget::TIME,
                .duration = 0,
                .adaptive = false,
            };
        }

        if (p["targets"].is<JsonArray>()) {
            auto targetsArray = p["targets"].as<JsonArray>();
            for (JsonObject t : targetsArray) {
                Target target{};
                auto type = t["type"].as<String>();
                if (type == "volumetric") {
                    target.type = TargetType::TARGET_TYPE_VOLUMETRIC;
                } else if (type == "ratio") {
                    target.type = TargetType::TARGET_TYPE_RATIO;
                } else if (type == "pressure") {
                    target.type = TargetType::TARGET_TYPE_PRESSURE;
                } else if (type == "flow") {
                    target.type = TargetType::TARGET_TYPE_FLOW;
                } else if (type == "pumped") {
                    target.type = TargetType::TARGET_TYPE_PUMPED;
                } else {
                    continue;
                }
                if (t["operator"].is<String>()) {
                    target.operator_ = t["operator"].as<String>() == "gte" ? TargetOperator::GTE : TargetOperator::LTE;
                } else {
                    target.operator_ = TargetOperator::GTE;
                }
                target.value = t["value"].as<float>();
                phase.targets.push_back(target);
            }
        }

        profile.phases.push_back(std::move(phase));
    }

    if (profile.phases.empty()) {
        ESP_LOGW("parseProfile", "Profile %s ('%s') rejected: phases array empty after parsing", profile.id.c_str(),
                 profile.label.c_str());
        return false;
    }
    if (profile.adaptive.enabled) {
        const bool timed = profile.adaptive.targetShotSeconds > 0;
        if (timed) {
            const auto &last = profile.phases.back();
            const auto count = std::count_if(last.targets.begin(), last.targets.end(), [](const Target &t) {
                return t.type == TargetType::TARGET_TYPE_VOLUMETRIC || t.type == TargetType::TARGET_TYPE_RATIO;
            });
            float availableSeconds = 0;
            for (const Phase &phase : profile.phases) {
                const float fallback = phase.adaptive.fallbackDuration;
                availableSeconds += fallback > 0 ? std::min(phase.duration, fallback) : phase.duration;
            }
            if (profile.type == "pro" && (!(last.duration > 0) || !(availableSeconds >= profile.adaptive.targetShotSeconds)))
                return false;
            if (last.phase != PhaseType::PHASE_TYPE_BREW || !last.valve || last.pumpIsSimple || last.pumpAdvanced.flow <= 0 ||
                count != 1 || last.getVolumetricTarget().operator_ != TargetOperator::GTE || !last.hasVolumetricTarget() ||
                (last.hasRatioTarget() && !(profile.dose > 0)) || !std::isfinite(profile.getTotalVolume()) ||
                profile.getTotalVolume() <= 0)
                return false;
        }
        for (const Phase &phase : profile.phases) {
            if (phase.pumpIsSimple || phase.pumpAdvanced.target != PumpTarget::PUMP_TARGET_FLOW) {
                ESP_LOGW("parseProfile", "Profile %s rejected: adaptive profiles require advanced flow phases",
                         profile.id.c_str());
                return false;
            }
            const auto &pump = phase.pumpAdvanced;
            if (!std::isfinite(pump.flow) || pump.flow < 0 || pump.flow > 15 || !std::isfinite(pump.pressure) ||
                pump.pressure < 0 || pump.pressure > 12 || (pump.flow > 0 && pump.pressure == 0) ||
                (phase.adaptive.targetOutflow > 0 && (profile.adaptive.drainLimited || !phase.program.flow.empty() ||
                                                      (timed && phase.phase == PhaseType::PHASE_TYPE_BREW))))
                return false;
        }
    }

    return true;
}

inline void writeProfile(JsonObject &obj, const Profile &profile) {
    obj["id"] = profile.id;
    obj["label"] = profile.label;
    obj["type"] = profile.type;
    obj["description"] = profile.description;
    obj["temperature"] = profile.temperature;
    obj["dose"] = profile.dose;
    obj["favorite"] = profile.favorite;
    obj["selected"] = profile.selected;
    obj["utility"] = profile.utility;
    if (profile.adaptive.enabled || profile.adaptive.drainLimited || profile.adaptive.maxFlowCorrection > 0.0f ||
        profile.adaptive.correctionSlewPerSecond > 0.0f || profile.adaptive.staleSampleMs > 0 ||
        profile.adaptive.tailSeconds > 0.0f || profile.adaptive.pauseRetentionMl > 0.0f ||
        profile.adaptive.resumeRetentionMl > 0.0f || profile.adaptive.pausePumpedMl > 0.0f ||
        profile.adaptive.maxShotSeconds > 0 || profile.adaptive.targetShotSeconds > 0 ||
        profile.adaptive.interpolateTemperature) {
        JsonObject adaptive = obj["adaptive"].to<JsonObject>();
        adaptive["enabled"] = profile.adaptive.enabled;
        adaptive["mode"] = profile.adaptive.drainLimited ? "drain" : "track";
        adaptive["maxFlowCorrection"] = profile.adaptive.maxFlowCorrection;
        adaptive["correctionSlewPerSecond"] = profile.adaptive.correctionSlewPerSecond;
        if (profile.adaptive.staleSampleMs)
            adaptive["staleSampleMs"] = profile.adaptive.staleSampleMs;
        adaptive["tailSeconds"] = profile.adaptive.tailSeconds;
        adaptive["pauseRetentionMl"] = profile.adaptive.pauseRetentionMl;
        adaptive["resumeRetentionMl"] = profile.adaptive.resumeRetentionMl;
        if (profile.adaptive.pausePumpedMl)
            adaptive["pausePumpedMl"] = profile.adaptive.pausePumpedMl;
        if (profile.adaptive.targetShotSeconds > 0)
            adaptive["targetShotSeconds"] = profile.adaptive.targetShotSeconds;
        if (profile.adaptive.maxShotSeconds)
            adaptive["maxShotSeconds"] = profile.adaptive.maxShotSeconds;
        adaptive["interpolateTemperature"] = profile.adaptive.interpolateTemperature;
    }

    auto phasesArray = obj["phases"].to<JsonArray>();
    for (const Phase &phase : profile.phases) {
        auto p = phasesArray.add<JsonObject>();
        p["name"] = phase.name;
        p["phase"] = phase.phase == PhaseType::PHASE_TYPE_PREINFUSION ? "preinfusion" : "brew";
        p["valve"] = phase.valve;
        p["duration"] = phase.duration;
        p["temperature"] = phase.temperature;
        if (!phase.program.empty())
            phase.program.write(p["program"].to<JsonObject>());
        if (phase.adaptive.targetOutflow > 0.0f || phase.adaptive.outflowBelow > 0.0f || phase.adaptive.pressureBelow >= 0.0f ||
            phase.adaptive.minRetentionMl >= 0.0f || phase.adaptive.maxRetentionMl >= 0.0f ||
            phase.adaptive.minimumDuration > 0.0f || phase.adaptive.holdDuration > 0.0f || phase.adaptive.debounceMs > 0 ||
            phase.adaptive.fallbackDuration > 0.0f) {
            JsonObject adaptive = p["adaptive"].to<JsonObject>();
            adaptive["targetOutflow"] = phase.adaptive.targetOutflow;
            adaptive["outflowBelow"] = phase.adaptive.outflowBelow;
            adaptive["pressureBelow"] = phase.adaptive.pressureBelow;
            adaptive["minRetentionMl"] = phase.adaptive.minRetentionMl;
            adaptive["maxRetentionMl"] = phase.adaptive.maxRetentionMl;
            adaptive["minimumDuration"] = phase.adaptive.minimumDuration;
            adaptive["holdDuration"] = phase.adaptive.holdDuration;
            adaptive["debounceMs"] = phase.adaptive.debounceMs;
            adaptive["fallbackDuration"] = phase.adaptive.fallbackDuration;
        }
        auto transition = p["transition"].to<JsonObject>();
        switch (phase.transition.type) {
        case TransitionType::LINEAR:
            transition["type"] = "linear";
            break;
        case TransitionType::EASE_IN:
            transition["type"] = "ease-in";
            break;
        case TransitionType::EASE_OUT:
            transition["type"] = "ease-out";
            break;
        case TransitionType::EASE_IN_OUT:
            transition["type"] = "ease-in-out";
            break;
        case TransitionType::INSTANT:
        default:
            transition["type"] = "instant";
            break;
        }
        if (phase.transition.target == TransitionTarget::VOLUMETRIC) {
            transition["target"] = "volumetric";
        } else if (phase.transition.target == TransitionTarget::PUMPED) {
            transition["target"] = "pumped";
        } else {
            transition["target"] = "time";
        }
        transition["duration"] = phase.transition.duration;
        transition["adaptive"] = phase.transition.adaptive;

        if (phase.pumpIsSimple) {
            p["pump"] = phase.pumpSimple;
        } else {
            auto pump = p["pump"].to<JsonObject>();
            pump["target"] = phase.pumpAdvanced.target == PumpTarget::PUMP_TARGET_PRESSURE ? "pressure" : "flow";
            pump["pressure"] = phase.pumpAdvanced.pressure;
            pump["flow"] = phase.pumpAdvanced.flow;
        }

        if (!phase.targets.empty()) {
            JsonArray targets = p["targets"].to<JsonArray>();
            for (const Target &t : phase.targets) {
                auto tObj = targets.add<JsonObject>();
                switch (t.type) {
                case TargetType::TARGET_TYPE_VOLUMETRIC:
                    tObj["type"] = "volumetric";
                    break;
                case TargetType::TARGET_TYPE_RATIO:
                    tObj["type"] = "ratio";
                    break;
                case TargetType::TARGET_TYPE_PRESSURE:
                    tObj["type"] = "pressure";
                    break;
                case TargetType::TARGET_TYPE_FLOW:
                    tObj["type"] = "flow";
                    break;
                case TargetType::TARGET_TYPE_PUMPED:
                    tObj["type"] = "pumped";
                    break;
                default:
                    break;
                }
                tObj["operator"] = t.operator_ == TargetOperator::LTE ? "lte" : "gte";
                tObj["value"] = t.value;
            }
        }
    }
}

#endif // PROFILE_H
