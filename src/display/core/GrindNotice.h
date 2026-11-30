#ifndef GRINDNOTICE_H
#define GRINDNOTICE_H

#include <GrindProgress.h>
#include <cstddef>
#include <cstdint>
#include <display/core/GrindRouting.h>
#include <string>

// The short text shown when a grind-by-weight start is refused or the grinder's grind ends in a fault. Pure and free of
// Arduino so it runs in a host test (test_grind_notice).
//
// Every text comes from a fixed table (short enough for the grind screen's pop-up, two lines at most). Nothing the
// grinder sends is ever copied into a text: the link is unauthenticated, so unknown codes and strings map to the generic
// text. An empty string means "no notice".

// How long a notice stays visible on the display and in the web telemetry.
constexpr uint32_t GRIND_NOTICE_MS = 3000;

// Longest text of the table. The spec asked for 24, but two approved texts ("GBW fault, unknown reason" 25,
// "GBW result screen, close it" 27) are longer; the bench check must confirm they fit.
constexpr size_t GRIND_NOTICE_MAX_CHARS = 27;

constexpr const char *GRIND_NOTICE_UNKNOWN = "GBW fault, unknown reason";

// Refusal codes the controller raises itself (the grinder never sends them).
constexpr const char *GRIND_REFUSAL_OUT_OF_RANGE = "OUT_OF_RANGE";
constexpr const char *GRIND_REFUSAL_NOT_CONNECTED = "NOT_CONNECTED";

// Why a start was refused: the pre-check reason (grindStartBlockReason), the grinder's start error code, or one of the
// controller's own codes above. `progress.devState` refines NOT_READY.
inline std::string grindRefusalNotice(const std::string &code, const GrindProgress &progress) {
    if (code == "NOT_READY") {
        if (progress.devState == "DONE") {
            return "GBW result screen, close it";
        }
        if (progress.devState == "SETTING") {
            return "GBW is in a menu";
        }
        if (progress.devState == "WARNING") {
            return "GBW motor fault, restart";
        }
        return "GBW not ready";
    }
    if (code == GRIND_REFUSAL_OUT_OF_RANGE) {
        return "Target outside GBW range";
    }
    if (code == "BUSY" || code == "UI_BUSY") {
        return "GBW busy, try again";
    }
    if (code == "COMMAND_IN_FLIGHT") {
        return "GBW start pending";
    }
    if (code == "UPDATING") {
        return "GBW is updating";
    }
    if (code == "MOTOR_DISABLED") {
        return "GBW motor disabled";
    }
    if (code == "LOAD_CELL_NOT_CONNECTED") {
        return "GBW load cell missing";
    }
    if (code == "LOAD_CELL_NO_DATA") {
        return "GBW load cell no data";
    }
    if (code == "LOAD_CELL_RATE_INVALID") {
        return "GBW load cell fault";
    }
    if (code == "TIMEOUT" || code == "SEND_FAILED") {
        return "GBW did not answer";
    }
    if (code == GRIND_REFUSAL_NOT_CONNECTED) {
        return "GBW not connected";
    }
    return GRIND_NOTICE_UNKNOWN;
}

// How a finished grind ended: the tracker's end reason and, when the grinder reported one, its result code. Normal
// results (OK, OVERSHOOT, MAX_PULSES) and a stop ordered by GaggiMate give no notice. Call it only once the tracker has
// ended (and, for End::DONE, once its result window is over).
inline std::string grindEndNotice(const GbwGrindTracker &tracker, const GrindProgress &progress) {
    switch (tracker.endReason()) {
    case GbwGrindTracker::End::LINK_LOST:
        return "GBW link lost";
    case GbwGrindTracker::End::START_TIMEOUT:
        return "GBW did not answer";
    case GbwGrindTracker::End::START_REFUSED:
        return grindRefusalNotice(tracker.error(), progress);
    case GbwGrindTracker::End::DONE:
        break;
    case GbwGrindTracker::End::STOPPED:
    case GbwGrindTracker::End::NONE:
    default:
        return "";
    }
    if (!tracker.hasResult()) {
        // Left the lead-in without a grind or a result: cancelled on the grinder. A grind that was seen but whose result
        // never arrived is not worth a message.
        return tracker.grindingSeen() ? "" : "GBW start cancelled";
    }
    const std::string &code = tracker.result().code;
    if (code == "OK" || code == "OVERSHOOT" || code == "MAX_PULSES") {
        return "";
    }
    if (code == "STOPPED") {
        return "Grind stopped on GBW";
    }
    if (code == "TIMEOUT") {
        return "GBW grind timed out";
    }
    if (code == "ERR_STALLED") {
        return "GBW motor stalled";
    }
    if (code == "ERR_NO_FLOW") {
        return "GBW no flow, check beans";
    }
    if (code == "ERR_SENSOR") {
        return "GBW scale error";
    }
    if (code == "ERR_TARE") {
        return "GBW tare failed";
    }
    if (code == "ERR_MOTOR") {
        return "GBW motor fault";
    }
    if (code == "ERR_NEG_WEIGHT") {
        return "GBW negative weight";
    }
    if (code == "UPDATE") {
        return "GBW update started";
    }
    return GRIND_NOTICE_UNKNOWN;
}

#endif // GRINDNOTICE_H
