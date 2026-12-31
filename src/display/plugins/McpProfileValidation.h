#pragma once
#include "../core/ProfileId.h"
#include "../core/constants.h"
#include "McpText.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <initializer_list>
#include <string_view>

namespace mcp::profile_detail {
struct Capabilities {
    bool pressure;
    bool dimming;
    bool volumetric;
};

inline bool oneOf(std::string_view value, std::initializer_list<std::string_view> choices) {
    return std::any_of(choices.begin(), choices.end(), [value](auto choice) { return value == choice; });
}

inline bool fields(JsonObjectConst obj, std::initializer_list<std::string_view> allowed) {
    if (obj.isNull())
        return false;
    // ArduinoJson's object iterator lacks the iterator traits required by C++17 algorithms.
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        auto key = it->key();
        if (!oneOf({key.c_str(), key.size()}, allowed))
            return false;
    }
    return true;
}

inline std::string_view text(JsonVariantConst v) {
    auto s = v.as<JsonString>();
    return s ? std::string_view(s.c_str(), s.size()) : std::string_view{};
}

inline bool printable(JsonVariantConst v, size_t limit) {
    return validText(v, limit) && text(v).find_first_not_of(' ') != std::string_view::npos;
}

inline bool userId(std::string_view id) {
    if (!isValidProfileId(id))
        return false;
    std::array<char, 64> lower{};
    for (size_t i = 0; i < id.size(); ++i) {
        char c = id[i];
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
        lower[i] = c;
    }
    // SD cards use case-insensitive FAT paths.
    return !oneOf({lower.data(), id.size()}, {"flush", "descale"});
}

inline bool number(JsonVariantConst v, double low, double high) {
    if (!v.is<double>())
        return false;
    double n = v.as<double>();
    return n >= low && n <= high && (n == 0 || v.as<float>() != 0);
}

inline bool pumpValue(JsonVariantConst v, double high, bool active) {
    return number(v, -1, -1) || number(v, active ? 0.1 : 0, high);
}

inline const char *validatePump(JsonObjectConst p, Capabilities caps) {
    auto pump = p["pump"];
    bool simple = pump.is<int>();
    if (simple) {
        if (!number(pump, 0, 100) || (!caps.dimming && pump != 0 && pump != 100))
            return "Invalid pump percent or dimming unavailable";
    } else {
        if (!caps.pressure || !caps.dimming)
            return "Advanced pump requires pressure and dimming";
        auto mode = text(pump["target"]);
        if (!fields(pump.as<JsonObjectConst>(), {"target", "pressure", "flow"}) || !oneOf(mode, {"pressure", "flow"}) ||
            !pumpValue(pump["pressure"], 12, mode == "pressure") || !pumpValue(pump["flow"], 15, mode == "flow"))
            return "Invalid pump mode, pressure or flow";
    }
    if (p["valve"] == 0 && (!simple || pump != 0))
        return "Pump must be off with valve closed";

    return nullptr;
}

inline const char *validateTransition(JsonObjectConst p, Capabilities caps) {
    auto t = p["transition"];
    const bool simple = p["pump"].is<int>();
    if (!t.isUnbound()) {
        auto kind = text(t["type"]);
        auto target = t["target"].isUnbound() ? std::string_view("time") : text(t["target"]);
        if (!fields(t.as<JsonObjectConst>(), {"type", "target", "duration", "adaptive"}) ||
            !oneOf(kind, {"instant", "linear", "ease-in", "ease-out", "ease-in-out"}) ||
            !oneOf(target, {"time", "volumetric", "pumped"}) || !t["adaptive"].is<bool>() ||
            !number(t["duration"], 0, target == "time" ? p["duration"].as<double>() : BREW_MAX_VOLUMETRIC) ||
            (simple && kind != "instant") || (target == "volumetric" && !caps.volumetric) ||
            (target == "pumped" && !caps.dimming))
            return "Invalid or unsupported transition";
    }

    return nullptr;
}

struct PhaseTargets {
    bool weight = false;
    bool pumped = false;
};

inline const char *validateTarget(JsonObjectConst item, Capabilities caps, double dose, PhaseTargets &seen) {
    auto kind = text(item["type"]);
    auto value = item["value"];
    if (!fields(item, {"type", "value", "operator"}) ||
        (!item["operator"].isUnbound() && !oneOf(text(item["operator"]), {"gte", "lte"})))
        return "Invalid target fields or operator";
    if (kind == "pressure")
        return caps.pressure && number(value, 0, 12) ? nullptr : "Invalid or unsupported pressure target";
    if (kind == "flow")
        return caps.dimming && number(value, 0, 15) ? nullptr : "Invalid or unsupported flow target";
    if (kind == "pumped") {
        if (!caps.dimming || !number(value, 0.1, BREW_MAX_VOLUMETRIC))
            return "Invalid or unsupported pumped target";
        seen.pumped = true;
    } else if (kind == "volumetric" || kind == "ratio") {
        if (seen.weight || !caps.volumetric || !number(value, 0.01, BREW_MAX_VOLUMETRIC) ||
            (kind == "ratio" && (dose < 1 || dose * value.as<double>() > BREW_MAX_VOLUMETRIC)))
            return "Expected one supported weight target, with positive dose for ratio";
        seen.weight = true;
    } else {
        return "Unknown target type";
    }
    return nullptr;
}

inline const char *validateTargets(JsonObjectConst p, Capabilities caps, double dose) {
    auto targets = p["targets"];
    if (!targets.isUnbound() && (!targets.is<JsonArrayConst>() || targets.size() > 5))
        return "Expected at most five targets per phase";
    PhaseTargets seen;
    for (JsonObjectConst item : targets.as<JsonArrayConst>()) {
        if (auto error = validateTarget(item, caps, dose, seen))
            return error;
    }
    auto t = p["transition"];
    const bool missingTarget = (t["target"] == "volumetric" && !seen.weight) || (t["target"] == "pumped" && !seen.pumped);
    if (missingTarget && t["duration"] == 0)
        return "Transition needs an explicit amount or corresponding target";
    return nullptr;
}

inline const char *validatePhase(JsonObjectConst p, Capabilities caps, double dose) {
    if (!fields(p, {"name", "phase", "valve", "duration", "temperature", "pump", "transition", "targets"}) ||
        !printable(p["name"], 48) || !oneOf(text(p["phase"]), {"preinfusion", "brew"}) || !p["valve"].is<int>() ||
        !number(p["valve"], 0, 1) || !number(p["duration"], 0.5, 300) ||
        (!p["temperature"].isUnbound() && !number(p["temperature"], 0, 100)))
        return "Invalid phase fields, valve, duration or brew temperature";
    if (auto error = validatePump(p, caps))
        return error;
    if (auto error = validateTransition(p, caps))
        return error;
    return validateTargets(p, caps, dose);
}

inline const char *validate(JsonObjectConst p, Capabilities caps) {
    if (!fields(p, {"id", "label", "type", "description", "temperature", "dose", "favorite", "selected", "utility", "phases"}) ||
        (!p["id"].isUnbound() && !userId(text(p["id"]))) || !printable(p["label"], 64) ||
        !validText(p["description"], 512, true) || !oneOf(text(p["type"]), {"standard", "pro"}))
        return "Invalid profile fields, ID, label, description or type";
    if (p["type"] == "pro" && (!caps.pressure || !caps.dimming))
        return "Pro profiles require pressure and dimming";
    for (auto key : {"favorite", "selected", "utility"})
        if (!p[key].isUnbound() && !p[key].is<bool>())
            return "Profile flags must be booleans";
    if (!number(p["temperature"], 0, 100) || (!p["dose"].isUnbound() && !number(p["dose"], 0, 0) && !number(p["dose"], 1, 100)))
        return "Expected brew temperature 0–100 C and dose 0 or 1–100 g";
    auto phases = p["phases"].as<JsonArrayConst>();
    if (!phases.size() || phases.size() > 12)
        return "Expected 1–12 phases";
    double seconds = 0;
    for (JsonObjectConst phase : phases) {
        if (auto error = validatePhase(phase, caps, p["dose"].as<double>()))
            return error;
        seconds += phase["duration"].as<double>();
    }
    return seconds > BREW_MAX_DURATION_MS / 1000 ? "Profile exceeds 300 seconds" : nullptr;
}
// A disconnected scale affects whether an edit can be applied, not the validity of a stored recipe.
inline Capabilities validationCaps(Capabilities caps, bool inspect) {
    if (inspect)
        caps.volumetric = true;
    return caps;
}
} // namespace mcp::profile_detail
