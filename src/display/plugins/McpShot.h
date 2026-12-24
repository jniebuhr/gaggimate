#pragma once
#include "../models/shot_log_format.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <memory>
#include <string>

namespace mcp {
inline const char *reason(unsigned code) {
    constexpr std::array<const char *, 10> names = {"unknown",  "volume", "pressure", "flow",         "pumped",
                                                    "duration", "safety", "aborted",  "holdReleased", "ratio"};
    return code < names.size() ? names[code] : names[0];
}
template <class File> const char *readHeader(File &file, ShotLogHeader &h) {
    if (file.read(reinterpret_cast<uint8_t *>(&h), sizeof h) != sizeof h || h.magic != SHOT_LOG_MAGIC || h.version < 7 ||
        h.version > SHOT_LOG_VERSION || h.headerSize != sizeof h || shotLogSampleSize(h) != sizeof(ShotLogSample) ||
        h.fieldsMask != SHOT_LOG_FIELDS_MASK_ALL)
        return "Unsupported shot log (requires full v7/v8)";
    if (!h.sampleCount || h.sampleCount > 2048 || file.size() != sizeof h + h.sampleCount * sizeof(ShotLogSample) ||
        h.phaseTransitionCount > 12)
        return "Incomplete or oversized shot log";
    for (unsigned i = 0; i < h.phaseTransitionCount; i++) {
        const auto &p = h.phaseTransitions[i];
        if (p.sampleIndex >= h.sampleCount || (i && p.sampleIndex <= h.phaseTransitions[i - 1].sampleIndex))
            return "Invalid phase boundaries";
    }
    return nullptr;
}
// Keep integer log units and every flag, including the settling tail. Read only the requested page.
template <class File> const char *rawPage(File &file, unsigned offset, JsonObject out) {
    ShotLogHeader h{};
    if (auto error = readHeader(file, h))
        return error;
    if (offset >= h.sampleCount || !file.seek(sizeof h + offset * sizeof(ShotLogSample)))
        return "Invalid raw sample offset";
    out["sampleCount"] = uint32_t(h.sampleCount);
    out["rawOffset"] = offset;
    auto columns = out["columns"].to<JsonArray>();
    for (auto key : {"ms", "targetTempDeciC", "tempDeciC", "targetDeciBar", "deciBar", "pumpCentiMlS", "targetCentiMlS",
                     "puckCentiMlS", "scaleCentiGS", "weightDeciG", "estimatedDeciG", "resistanceX100", "flags", "pumpedDeciMl"})
        columns.add(key);
    auto samples = out["samples"].to<JsonArray>();
    const unsigned end = std::min<unsigned>(offset + 32, h.sampleCount);
    for (unsigned i = offset; i < end; ++i) {
        ShotLogSample s{};
        if (file.read(reinterpret_cast<uint8_t *>(&s), sizeof s) != sizeof s)
            return "Incomplete shot log";
        auto row = samples.add<JsonArray>();
        row.add(uint32_t(s.t));
        for (int value : std::array<int, 13>{s.tt, s.ct, s.tp, s.cp, s.fl, s.tf, s.pf, s.vf, s.v, s.ev, s.pr, s.si, s.wp})
            row.add(value);
    }
    if (end < h.sampleCount)
        out["nextRawOffset"] = end;
    return nullptr;
}
inline void appendPoint(JsonArray points, const ShotLogSample &s) {
    auto row = points.add<JsonObject>();
    // Packed records are 30 bytes apart. Do not bind ArduinoJson's reference to an unaligned field.
    const uint32_t timestamp = s.t;
    row["ms"] = timestamp;
    row["bar"] = s.cp / 10.0;
    row["tempC"] = s.ct / 10.0;
    row["pumpMlS"] = s.fl / 100.0;
    row["puckMlS"] = s.pf / 100.0;
    row["estimatedG"] = s.ev / 10.0;
}
struct ShotSummary {
    uint32_t active = 0;
    uint64_t weightedTemperature = 0;
    uint32_t elapsed = 0;
    unsigned peak = 0;
    unsigned low = 65535;
    unsigned high = 0;
    void add(const ShotLogSample &s, uint32_t delta) {
        active++;
        // Match the Web Analyzer's right-endpoint time weighting on active samples only.
        weightedTemperature += uint64_t(s.ct) * delta;
        elapsed += delta;
        if (s.cp > peak)
            peak = s.cp;
        if (s.ct < low)
            low = s.ct;
        if (s.ct > high)
            high = s.ct;
    }
    void write(JsonObject out) const {
        out["activeSamples"] = active;
        out["activeAvgTempC"] = elapsed ? weightedTemperature / (10.0 * elapsed) : low / 10.0;
        out["tempRangeC"] = (high - low) / 10.0;
        out["activePeakBar"] = peak / 10.0;
    }
};
struct PhaseTracker {
    const ShotLogHeader &h;
    JsonArray phases;
    uint32_t phase = 0;
    uint32_t start = 0;
    void finish(uint32_t end, unsigned code) const {
        const auto &p = h.phaseTransitions[phase - 1];
        auto row = phases.add<JsonObject>();
        row["phase"] = p.phaseNumber + 1;
        row["name"] = std::string(p.phaseName, strnlen(p.phaseName, sizeof p.phaseName));
        row["startMs"] = start;
        row["durationMs"] = end - start;
        row["exit"] = reason(code);
    }
    void advance(uint32_t i, const ShotLogSample &s) {
        if (phase < h.phaseTransitionCount && i == h.phaseTransitions[phase].sampleIndex) {
            const auto &next = h.phaseTransitions[phase];
            if (phase)
                finish(s.t, next.phaseNumber == h.phaseTransitions[phase - 1].phaseNumber + 1 ? next.transitionReason : 0);
            start = s.t;
            phase++;
        }
    }
    void complete(uint32_t stop) const {
        if (phase)
            finish(stop, phase == h.phaseTransitionCount && phase < 12 ? h.finalExitReason : 0);
    }
};
// Read in blocks. Never allocate a full recording or use client input as a path.
template <class File> const char *analyze(File &file, bool includeCurve, JsonObject out) {
    ShotLogHeader h{};
    if (const char *error = readHeader(file, h))
        return error;
    PhaseTracker phases{h, out["phases"].to<JsonArray>()};
    ShotSummary summary;
    JsonArray points;
    if (includeCurve)
        points = out["points"].to<JsonArray>();
    using Block = std::array<ShotLogSample, 32>;
    std::unique_ptr<Block> block(new (std::nothrow) Block);
    if (!block)
        return "Out of memory";
    uint32_t last = 0;
    uint32_t stop = 0;
    bool settling = false;
    for (uint32_t i = 0; i < h.sampleCount; i++) {
        if (i % block->size() == 0) {
            size_t bytes = std::min<uint32_t>(block->size(), h.sampleCount - i) * sizeof(ShotLogSample);
            if (file.read(reinterpret_cast<uint8_t *>(block->data()), bytes) != bytes)
                return "Incomplete shot log";
        }
        const auto &s = (*block)[i % block->size()];
        if (i && s.t <= last)
            return "Invalid sample timestamps";
        const uint32_t delta = i ? s.t - last : 0;
        last = s.t;
        if (s.si & SYSTEM_INFO_EXTENDED_RECORDING) {
            if (!settling)
                stop = s.t;
            settling = true;
            continue;
        }
        if (settling)
            return "Invalid recording tail";
        stop = s.t;
        phases.advance(i, s);
        if (!points.isNull() && i % ((h.sampleCount + 39) / 40) == 0)
            appendPoint(points, s);
        summary.add(s, delta);
    }
    if (!summary.active)
        return "No active samples";
    phases.complete(stop);
    summary.write(out);
    out["stopMs"] = stop;
    out["stopReason"] = reason(h.finalExitReason);
    out["phaseTableAtCapacity"] = h.phaseTransitionCount == 12;
    return nullptr;
}
} // namespace mcp
