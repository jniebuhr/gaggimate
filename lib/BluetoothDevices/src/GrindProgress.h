#pragma once
#include "GrinderSettings.h"
#include <cstdint>
#include <string>

// Outcome of one grind that a grinder with its own scale reports.
struct GrindResult {
    uint32_t seq = 0;          // counter of the grinder, 1-based since its boot
    std::string code;          // driver-specific, e.g. "OK", "OVERSHOOT", "STOPPED"
    float target = 0.0f;       // grams
    float finalWeight = 0.0f;  // grams
    bool weightSettled = false; // finalWeight is the settled weight, not the last live reading
};

// What a grind-by-weight grinder reports while it grinds.
struct GrindProgress {
    GrinderState state = GrinderState::UNKNOWN;
    bool leadIn = false;       // start accepted, the grinder waits before the motor runs
    bool weightValid = false;  // weight holds a reading
    float weight = 0.0f;       // grams on the grinder's scale
    float target = -1.0f;      // grams, negative when no grind is running or about to
    std::string phase;         // driver-specific grind phase while grinding, else empty
    std::string blocked;       // why a start would be refused right now, empty when it would not
    std::string devState;      // driver-specific detail of the grinder's own state (e.g. "DONE", "SETTING"), empty if unknown
    std::string startError;   // error code of the last refused start, cleared by the next start
    bool hasResult = false;    // result holds the last grind finished since connecting
    GrindResult result;
};
