#include "../../src/display/plugins/McpShot.h"
#include <cassert>
#include <iostream>
#include <vector>
template <size_t N> struct Recording {
    ShotLogHeader header{};
    std::array<ShotLogSample, N> samples{};
    size_t pos = 0;
    bool seek(size_t offset) {
        pos = offset;
        return pos < size();
    }
    size_t size() const { return sizeof(header) + sizeof(samples); }
    size_t read(uint8_t *bytes, size_t n) {
        if (pos + n > size())
            return 0;
        memcpy(bytes, reinterpret_cast<uint8_t *>(this) + pos, n);
        pos += n;
        return n;
    }
};
int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--stdin")) {
        struct Log {
            std::vector<uint8_t> bytes;
            size_t pos = 0;
            size_t size() const { return bytes.size(); }
            size_t read(uint8_t *dst, size_t n) {
                if (n > size() - pos)
                    return 0;
                memcpy(dst, bytes.data() + pos, n);
                pos += n;
                return n;
            }
        };
        Log log;
        constexpr size_t maxBytes = sizeof(ShotLogHeader) + 2048 * sizeof(ShotLogSample);
        log.bytes.resize(maxBytes + 1);
        std::cin.read(reinterpret_cast<char *>(log.bytes.data()), log.bytes.size());
        log.bytes.resize(std::cin.gcount());
        JsonDocument output;
        if (mcp::analyze(log, true, output.to<JsonObject>()))
            return 1;
        serializeJson(output, std::cout);
        return 0;
    }
    Recording<4> f;
    auto &h = f.header;
    h.magic = SHOT_LOG_MAGIC;
    h.version = 8;
    h.headerSize = sizeof h;
    h.fieldsMask = SHOT_LOG_FIELDS_MASK_ALL;
    h.sampleCount = 4;
    h.phaseTransitionCount = 2;
    h.phaseTransitions[1] = {2, 1, PHASE_EXIT_REASON_DURATION, "Brew"};
    h.finalExitReason = PHASE_EXIT_REASON_TARGET_RATIO;
    for (int i = 0; i < 4; i++) {
        f.samples[i].t = i * 250;
        f.samples[i].ct = 920 + i * 10;
        f.samples[i].cp = 30 + i * 30;
    }
    f.samples[3].si = SYSTEM_INFO_EXTENDED_RECORDING;
    JsonDocument doc;
    Recording<33> raw;
    raw.header = h;
    raw.header.sampleCount = 33;
    raw.samples[32].t = 123456;
    raw.samples[32].pf = -123;
    raw.samples[32].si = SYSTEM_INFO_EXTENDED_RECORDING;
    assert(!mcp::rawPage(raw, 0, doc.to<JsonObject>()));
    assert(doc["nextRawOffset"] == 32 && doc["samples"].size() == 32 && measureJson(doc) < 8192);
    raw.pos = 0;
    assert(!mcp::rawPage(raw, 32, doc.to<JsonObject>()));
    assert(doc["nextRawOffset"].isUnbound() && doc["samples"].size() == 1);
    assert(doc["samples"][0][0] == 123456 && doc["samples"][0][7] == -123);
    assert(doc["samples"][0][12] == SYSTEM_INFO_EXTENDED_RECORDING);
    auto run = [&]() {
        f.pos = 0;
        return mcp::analyze(f, true, doc.to<JsonObject>());
    };
    assert(!mcp::analyze(f, false, doc.to<JsonObject>()));
    assert(doc["points"].isUnbound() && doc["phases"].size() == 2);
    assert(!run());
    assert(doc["activeSamples"] == 3);
    assert(doc["points"][1]["ms"] == 250);
    assert(doc["stopMs"] == 750);
    assert(doc["activePeakBar"] == 9);
    assert(doc["activeAvgTempC"] == 93.5);
    f.samples[1].t = 125;
    assert(!run());
    assert(doc["activeAvgTempC"] == 93.75);
    f.samples[1].t = 250;
    assert(doc["points"].size() == 3);
    assert(doc["phases"][0]["exit"] == "duration");
    assert(doc["phases"][1]["durationMs"] == 250);
    assert(doc["phases"][1]["exit"] == "ratio");
    h.phaseTransitions[1].phaseNumber = 3;
    assert(!run());
    assert(doc["phases"][0]["exit"] == "unknown");
    h.phaseTransitionCount = 1;
    f.samples[1].si = SYSTEM_INFO_EXTENDED_RECORDING;
    f.samples[2].si = SYSTEM_INFO_EXTENDED_RECORDING;
    assert(!run());
    assert(doc["activeSamples"] == 1);
    assert(doc["activeAvgTempC"] == 92);
    assert(doc["stopMs"] == 250);
    f.samples[2].si = 0;
    assert(run());
    f.samples[1].si = 0;
    h.phaseTransitionCount = 13;
    assert(run());
    h.phaseTransitionCount = 2;
    h.sampleCount = 5;
    assert(run());
    h.sampleCount = 4;
    f.samples[2].t = 1;
    assert(run());
    h.version = 6;
    assert(run());
}
