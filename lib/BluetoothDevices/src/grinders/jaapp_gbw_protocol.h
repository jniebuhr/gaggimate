#pragma once
#include "GrindProgress.h"
#include "GrinderSettings.h"
#include "bookoo_motto_protocol.h"
#include <cstddef>
#include <cstdint>
#include <string>

// jaapp-gbw: BLE protocol of the Smart Grind By Weight grinder (GBW). It follows the Bookoo Motto 80 conventions (fragment
// frame v1, request/response/broadcast JSON, appHello handshake), so framing is shared with the Motto driver.
// Contract and conformance vectors: docs/JAAPP-GBW-PROTOCOL.md and tools/tests/jgbw_vectors.json in the Smart Grind By
// Weight repository; test/test_jaapp_gbw runs a copy of the vectors.
namespace jgbw {

constexpr const char *PROTOCOL_NAME = "jaapp-gbw";
// Advertised name; no serial suffix. The service UUID is not part of the advertisement.
constexpr const char *DEVICE_NAME_PREFIX = PROTOCOL_NAME;
constexpr const char *SERVICE_UUID = "6a676277-0001-4aff-b7f7-6a6161707021";
constexpr const char *RX_CHARACTERISTIC_UUID = "6a676277-0002-4aff-b7f7-6a6161707021"; // client -> grinder
constexpr const char *TX_CHARACTERISTIC_UUID = "6a676277-0003-4aff-b7f7-6a6161707021"; // grinder -> client

// True for an advertised name that starts with "jaapp-gbw". A board on older firmware advertises another name and speaks
// another protocol; it is not claimed.
bool matchesDeviceName(const std::string &name);

constexpr int PROTO_VERSION = 1;

// Protocol ranges; a grinder may narrow them in baseInfo, never widen them.
constexpr float DOSE_MIN_G = 5.0f;
constexpr float DOSE_MAX_G = 60.0f;
constexpr float GRIND_SIZE_MAX = 999.9f;
constexpr int RPM_MAX = 9999;

// Client timing: one request in flight, answered within 5 s (section 7.5 of the protocol).
constexpr uint32_t RESPONSE_TIMEOUT_MS = 5000;
constexpr uint32_t RATE_LIMIT_RETRY_MS = 1100; // the grinder stores one change per second
constexpr uint32_t BUSY_RETRY_MS = 300;        // BUSY and UI_BUSY: retry shortly
constexpr uint8_t PROFILE_MAX_ATTEMPTS = 3;    // per wanted value, for failures that are not a wait for the grinder's state
constexpr uint32_t START_LEAD_IN_MS = 3000;
constexpr uint32_t START_HOLD_GRACE_MS = 2000; // added to the lead-in before a start that never shows up is given up

// Grinder state as announced by periodInfo.devState; strings this client does not know map to UNKNOWN.
enum class DevState : uint8_t { UNKNOWN, IDLE, STARTING, GRINDING, DONE, SETTING, UPDATING, WARNING };
DevState parseDevState(const char *devState);
// The wire name of a state ("UNKNOWN" for anything else); the inverse of parseDevState().
const char *devStateName(DevState state);
// STARTING counts as BUSY: the motor is not running yet.
GrinderState toGrinderState(DevState state);

// What the grinder accepts, from baseInfo (section 5.2 of the protocol). Nothing is accepted until usable is true.
struct Capabilities {
    bool usable = false; // device is "jaapp-gbw" and proto is 1
    bool grindByWeight = false;
    bool profile = false;
    bool grindSize = false;
    bool rpm = false;
    float doseMin = DOSE_MIN_G;
    float doseMax = DOSE_MAX_G;
    float grindSizeMax = GRIND_SIZE_MAX;
    int rpmMax = RPM_MAX;
};

// The Profile Dose in the units of the wire: tenths of a gram and of the grind size unit; negative means not set.
struct Profile {
    int doseTenths = -1;
    int grindSizeTenths = -1;
    int rpm = -1;
    std::string grindUnit; // empty: no unit, only with a grind size

    bool hasDose() const { return doseTenths >= 0; }
    bool hasGrindSize() const { return grindSizeTenths >= 0; }
    bool hasRpm() const { return rpm >= 0; }
    bool operator==(const Profile &other) const {
        return doseTenths == other.doseTenths && grindSizeTenths == other.grindSizeTenths && rpm == other.rpm &&
               grindUnit == other.grindUnit;
    }
    bool operator!=(const Profile &other) const { return !(*this == other); }
};

// Builds the profile to send for a recipe: only fields the grinder takes (flags) and inside its limits. A dose that
// cannot be sent leaves nothing to send (false); a size or rpm that cannot be sent is left out and named in dropped.
bool profileFromSettings(const GrinderSettings &settings, const Capabilities &caps, Profile &profile, std::string &dropped);

// Requests. Numbers go out with one decimal, rounded half away from zero as the grinder rounds them.
std::string buildHandshakeRequest();
std::string buildProfileGetRequest();
// Replaces the whole Profile Dose: a field the profile lacks is cleared on the grinder. select brings the PROFILE page up.
std::string buildProfileSetRequest(const Profile &profile, bool select);
std::string buildStartRequest(float grams);
std::string buildStopRequest();
std::string buildResultGetRequest();

// periodInfo broadcast
struct PeriodInfo {
    DevState state = DevState::UNKNOWN;
    bool weightValid = false;
    float weight = 0.0f;
    std::string phase;
    float target = -1.0f;
    int leadInMs = -1;
    std::string blocked; // empty when null
    uint32_t resultSeq = 0;
    uint32_t profileRev = 0;
};

// Which object answered a request; HANDSHAKE only ever carries a failure, a successful appHello has no response.
enum class Reply : uint8_t { NONE, HANDSHAKE, PROFILE, RUN, RESULT, ERROR_OBJECT };

struct Message {
    // broadcast.baseInfo
    bool hasBaseInfo = false;
    Capabilities caps;
    std::string firmwareVersion;
    uint32_t releaseVersion = 0;
    std::string serialNumber;

    // broadcast.periodInfo
    bool hasPeriodInfo = false;
    PeriodInfo period;

    // broadcast.grindResult
    bool hasResultBroadcast = false;

    // response: which object answered, success or failure
    Reply reply = Reply::NONE;
    bool success = false;
    std::string errorCode;
    std::string errorMessage;
    std::string errorField;

    // response.grindProfile data
    bool hasProfile = false;
    Profile profile;
    bool changed = false;
    bool selected = false;

    // response.grindRun data: start answers leadInMs, stop answers accepted
    int leadInMs = -1;
    bool stopAccepted = false;

    // grindResult data of a response or a broadcast
    bool hasResult = false;
    GrindResult result;
};

// Parses one reassembled JSON message; false when it is not valid JSON.
bool parseMessage(const std::string &json, Message &message);

// Drives the profile transfer from what the grinder reports. Pure logic without radio or clock: the driver feeds it
// events and asks what to send next. The rules follow section 7 of the protocol:
//  - a set is sent only while devState is IDLE, WARNING or SETTING, never from a start until its end, and only if the
//    grinder's own profile (read with get) differs from the wanted one (compare-first);
//  - RATE_LIMITED waits 1.1 s, BUSY and UI_BUSY a short moment, anything else 1.1 s; each counts as an attempt and
//    PROFILE_MAX_ATTEMPTS attempts per wanted value end the transfer until the next want();
//  - NOT_READY, EDIT_IN_PROGRESS, COMMAND_IN_FLIGHT and UPDATING are the grinder's state: wait for the next devState
//    change, no attempt counted;
//  - a new profileRev (an edit made on the grinder) only triggers a re-read; the wanted profile is never pushed again
//    unless want() is called again.
// A point in time on the unsigned millisecond clock, valid across the 32-bit wrap; passed() is true while none is set.
struct Deadline {
    bool armed = false;
    uint32_t at = 0;
    void set(uint32_t now, uint32_t afterMs) {
        armed = true;
        at = now + afterMs;
    }
    // Disarms once passed, so a deadline that is never looked at again cannot flip back after 2^31 ms.
    bool passed(uint32_t now) {
        if (armed && static_cast<int32_t>(now - at) >= 0) {
            armed = false;
        }
        return !armed;
    }
};

class ProfileTransfer {
  public:
    enum class Action : uint8_t { NONE, GET, SET };

    // New connection: forgets everything about the grinder and the wanted profile.
    void reset();
    // The profile to put on the grinder; replaces an earlier one, also one still waiting or given up on.
    void want(const Profile &profile);
    void clearWanted();
    bool hasWanted() const { return wantedValid; }
    const Profile &getWanted() const { return wanted; }
    // True once the grinder holds the wanted profile or it has been sent.
    bool isDelivered() const { return delivered; }
    bool hasGivenUp() const { return gaveUp; }

    // Every periodInfo. The first one after reset() fixes the baseline of profileRev.
    void onPeriod(DevState state, uint32_t profileRev, uint32_t now);

    // What to send now; call only when no request is in flight. Then report it with onSent().
    Action next(uint32_t now);
    void onSent(Action action);
    // Response to the last request sent for action (get or set).
    void onProfileResponse(Action action, bool success, bool exists, const Profile &profile, const std::string &errorCode,
                           uint32_t now, bool changed = true);
    // No answer within RESPONSE_TIMEOUT_MS.
    void onTimeout(Action action, uint32_t now);

    // A start has priority: no profile request is sent from the request until the grind is over.
    void onStartRequested(uint32_t now);
    void onStartAccepted(uint32_t now, uint32_t leadInMs);
    void onStartFailed();
    bool isHeldByStart() const { return hold; }

    // What the grinder is known to hold (after a get or a set).
    bool isDeviceKnown() const { return deviceKnown; }
    bool deviceHasProfile() const { return deviceExists; }
    const Profile &getDeviceProfile() const { return device; }

  private:
    static bool acceptsProfile(DevState state) {
        return state == DevState::IDLE || state == DevState::WARNING || state == DevState::SETTING;
    }
    void failed(Action action, uint32_t retryAfterMs, uint32_t now);

    Profile wanted;
    Profile sentProfile; // wanted when the set in flight was sent
    bool wantedValid = false;
    bool delivered = false;
    bool gaveUp = false;
    uint8_t attempts = 0;
    Deadline retryAt;
    bool waitForStateChange = false;
    DevState stateAtRefusal = DevState::UNKNOWN;

    Profile device;
    bool deviceKnown = false;
    bool deviceExists = false;
    bool needGet = false;
    uint8_t getAttempts = 0;
    Deadline getRetryAt;
    uint32_t revisionsSeen = 0;  // counts profileRev changes
    uint32_t revisionAtGet = 0;  // revisionsSeen when the get in flight was sent

    bool periodSeen = false;
    uint32_t lastRev = 0;
    DevState state = DevState::UNKNOWN;

    bool hold = false;
    bool holdSawActive = false;
    uint32_t holdSince = 0;
    uint32_t holdLeadInMs = START_LEAD_IN_MS;
};

} // namespace jgbw
