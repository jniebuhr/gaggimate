#ifndef GRINDDOSE_H
#define GRINDDOSE_H

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <display/core/GrindRouting.h>

// The dose-in a finished grind leaves for the next shot's history note (chg007). Pure and free of Arduino so it runs in
// a host test (test_grind_dose).
//
// The grind's real weight is never written to the profile dose or the brew target; only the shot history note takes it.
// A value is used for a dose from a grind-by-weight grinder that settled on a normal result, or from a volumetric Bluetooth
// scale grind that ended within GRIND_SCALE_TOLERANCE_G of its target. Anything else gives no value (0).

// Accepted range of a dose, in grams, after rounding to 0.1 g.
constexpr float GRIND_DOSE_MIN_G = 1.0f;
constexpr float GRIND_DOSE_MAX_G = 100.0f;

// A scale grind counts when its weight is at most this far below the target (or above it).
constexpr float GRIND_SCALE_TOLERANCE_G = 1.0f;

// Grams rounded to 0.1 g as an integer count of tenths; 0 when not finite or outside the accepted range.
inline int grindDoseTenths(float grams) {
    if (!std::isfinite(grams) || grams < GRIND_DOSE_MIN_G - 0.05f || grams > GRIND_DOSE_MAX_G + 0.05f) {
        return 0;
    }
    const long tenths = std::lround(static_cast<double>(grams) * 10.0);
    if (tenths < static_cast<long>(GRIND_DOSE_MIN_G * 10.0f) || tenths > static_cast<long>(GRIND_DOSE_MAX_G * 10.0f)) {
        return 0;
    }
    return static_cast<int>(tenths);
}

// The dose rounded to 0.1 g, or 0 when it is not a usable dose.
inline float roundGrindDose(float grams) {
    const int tenths = grindDoseTenths(grams);
    return tenths > 0 ? tenths / 10.0f : 0.0f;
}

// The dose of a finished grind-by-weight grind: only when the grinder ended it normally (End::DONE), with a result whose
// weight is settled and whose code is OK, OVERSHOOT or MAX_PULSES. Stopped, timed out or faulted grinds give no value.
inline float gbwGrindDose(const GbwGrindTracker &tracker) {
    if (tracker.endReason() != GbwGrindTracker::End::DONE || !tracker.hasResult()) {
        return 0.0f;
    }
    const GrindResult &result = tracker.result();
    if (!result.weightSettled) {
        return 0.0f;
    }
    if (result.code != "OK" && result.code != "OVERSHOOT" && result.code != "MAX_PULSES") {
        return 0.0f;
    }
    return roundGrindDose(result.finalWeight);
}

// The dose of a finished Bluetooth-scale grind: only for a volumetric grind (weighed by the scale), and when the weight is
// not more than GRIND_SCALE_TOLERANCE_G below the target. Time-based grinds give no value.
inline float scaleGrindDose(bool volumetric, float target, float grams) {
    if (!volumetric) {
        return 0.0f;
    }
    const int targetTenths = grindDoseTenths(target);
    const int gramsTenths = grindDoseTenths(grams);
    if (targetTenths == 0 || gramsTenths == 0) {
        return 0.0f;
    }
    const int toleranceTenths = static_cast<int>(GRIND_SCALE_TOLERANCE_G * 10.0f + 0.5f);
    if (gramsTenths < targetTenths - toleranceTenths) {
        return 0.0f;
    }
    return gramsTenths / 10.0f;
}

// The dose written into a kept shot's history note: the grind's dose when there is one, otherwise the profile dose.
inline float shotNoteDose(float grindDose, float profileDose) {
    return grindDose > 0.0f ? grindDose : profileDose;
}

// Where shotNoteDose took its value from: "grind" for a grind's dose, "profile" for the profile dose, nullptr when there
// is no dose. Stored in the note as doseInSource.
inline const char *shotNoteDoseSource(float grindDose, float profileDose) {
    if (grindDose > 0.0f) {
        return "grind";
    }
    return profileDose > 0.0f ? "profile" : nullptr;
}

// The doseInSource to store when a note is saved (req:history:notes:save). Doses are numeric strings as in the note.
// - incoming dose empty, <= 0 or unparsable: nullptr (no dose, no source)
// - dose changed vs the stored one (>= 0.05 g apart, or stored empty/invalid): "manual", the incoming source is ignored
// - dose unchanged: a valid incoming source, else a valid stored source, else nullptr (legacy shots stay unmarked)
// Valid sources are "grind", "profile" and "manual". Returned pointers are string literals.
inline const char *resolveDoseInSource(const char *storedDose, const char *storedSource, const char *incomingDose,
                                       const char *incomingSource) {
    // Doses are compared in whole hundredths of a gram, so a 0.05 g change is not lost to float rounding.
    const auto parseDose = [](const char *text, long &hundredths) {
        if (text == nullptr || text[0] == '\0') {
            return false;
        }
        char *end = nullptr;
        const double value = std::strtod(text, &end);
        if (end == text || !std::isfinite(value) || value <= 0.0 || value > 1.0e6) {
            return false;
        }
        hundredths = std::lround(value * 100.0);
        return true;
    };
    const auto validSource = [](const char *source) -> const char * {
        if (source == nullptr) {
            return nullptr;
        }
        if (std::strcmp(source, "grind") == 0) {
            return "grind";
        }
        if (std::strcmp(source, "profile") == 0) {
            return "profile";
        }
        if (std::strcmp(source, "manual") == 0) {
            return "manual";
        }
        return nullptr;
    };

    long incoming = 0;
    if (!parseDose(incomingDose, incoming)) {
        return nullptr;
    }
    long stored = 0;
    if (!parseDose(storedDose, stored) || std::labs(incoming - stored) >= 5) {
        return "manual";
    }
    if (const char *source = validSource(incomingSource)) {
        return source;
    }
    return validSource(storedSource);
}

// The pending grind dose, handed from the grind (loop task) to the next shot (history task). One 32-bit atomic holds the
// tenths of grams (low 16 bits, 0 = no value) and a generation id (high 16 bits) that changes on every set or clear, so
// a shot can peek the value with its id and consume it only while that id is still current. A newer grind is never
// cleared by an older shot. Lock-free on the ESP32.
class PendingGrindDose {
  public:
    using Generation = uint16_t;

    struct Peek {
        float grams = 0.0f; // 0 = no value
        Generation generation = 0;
    };

    // Replaces the pending dose. A value that is not a usable dose clears it.
    void set(float grams) { replace(static_cast<uint16_t>(grindDoseTenths(grams))); }

    // The pending dose and its id, without consuming it.
    Peek peek() const {
        const uint32_t value = packed_.load();
        Peek result;
        result.grams = gramsOf(value);
        result.generation = generationOf(value);
        return result;
    }

    // Consumes the pending dose only while its id is still `generation`. Returns false when there is no value or a newer
    // set or clear has happened since the peek.
    bool consumeIfGeneration(Generation generation) {
        uint32_t value = packed_.load();
        while (generationOf(value) == generation && gramsOf(value) > 0.0f) {
            if (packed_.compare_exchange_weak(value, pack(generation, 0))) {
                return true;
            }
        }
        return false;
    }

    // Takes the pending dose regardless of its id; 0 when there is none.
    float take() {
        uint32_t value = packed_.load();
        while (gramsOf(value) > 0.0f) {
            if (packed_.compare_exchange_weak(value, pack(generationOf(value), 0))) {
                return gramsOf(value);
            }
        }
        return 0.0f;
    }

    // Clears the pending dose (for example a new grind start or entering standby).
    void clear() { replace(0); }

  private:
    // Read-modify-write: the next generation is computed from the value it replaces, so concurrent set/clear calls
    // never produce the same id.
    void replace(uint16_t tenths) {
        uint32_t value = packed_.load();
        while (!packed_.compare_exchange_weak(value, pack(static_cast<Generation>(generationOf(value) + 1), tenths))) {
        }
    }

    static uint32_t pack(Generation generation, uint16_t tenths) {
        return (static_cast<uint32_t>(generation) << 16) | tenths;
    }
    static Generation generationOf(uint32_t value) { return static_cast<Generation>(value >> 16); }
    static float gramsOf(uint32_t value) {
        const uint16_t tenths = static_cast<uint16_t>(value & 0xFFFF);
        return tenths > 0 ? tenths / 10.0f : 0.0f;
    }

    std::atomic<uint32_t> packed_{0};
};

#endif // GRINDDOSE_H
