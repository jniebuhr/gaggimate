#include "jaapp_gbw_protocol.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace jgbw {

bool matchesDeviceName(const std::string &name) { return name.rfind(DEVICE_NAME_PREFIX, 0) == 0; }

DevState parseDevState(const char *devState) {
    if (devState == nullptr) {
        return DevState::UNKNOWN;
    }
    static const struct {
        const char *name;
        DevState state;
    } STATES[] = {{"IDLE", DevState::IDLE},         {"STARTING", DevState::STARTING}, {"GRINDING", DevState::GRINDING},
                  {"DONE", DevState::DONE},         {"SETTING", DevState::SETTING},   {"UPDATING", DevState::UPDATING},
                  {"WARNING", DevState::WARNING},   {"UNKNOWN", DevState::UNKNOWN}};
    for (const auto &entry : STATES) {
        if (strcmp(devState, entry.name) == 0) {
            return entry.state;
        }
    }
    return DevState::UNKNOWN;
}

const char *devStateName(DevState state) {
    switch (state) {
    case DevState::IDLE:
        return "IDLE";
    case DevState::STARTING:
        return "STARTING";
    case DevState::GRINDING:
        return "GRINDING";
    case DevState::DONE:
        return "DONE";
    case DevState::SETTING:
        return "SETTING";
    case DevState::UPDATING:
        return "UPDATING";
    case DevState::WARNING:
        return "WARNING";
    case DevState::UNKNOWN:
    default:
        return "UNKNOWN";
    }
}

GrinderState toGrinderState(DevState state) {
    switch (state) {
    case DevState::IDLE:
        return GrinderState::IDLE;
    case DevState::GRINDING:
        return GrinderState::GRINDING;
    case DevState::STARTING:
    case DevState::DONE:
    case DevState::SETTING:
    case DevState::UPDATING:
    case DevState::WARNING:
        return GrinderState::BUSY;
    case DevState::UNKNOWN:
    default:
        return GrinderState::UNKNOWN;
    }
}

static int tenthsOf(double value) { return static_cast<int>(std::lround(value * 10.0)); }

bool profileFromSettings(const GrinderSettings &settings, const Capabilities &caps, Profile &profile, std::string &dropped) {
    profile = Profile();
    dropped.clear();
    if (!caps.usable || !caps.profile) {
        dropped = "no profile support";
        return false;
    }
    if (!std::isfinite(settings.dose) || settings.dose < 0.0f) {
        dropped = "no dose";
        return false;
    }
    const int dose = tenthsOf(settings.dose);
    if (dose < tenthsOf(caps.doseMin) || dose > tenthsOf(caps.doseMax)) {
        dropped = "dose out of range";
        return false;
    }
    profile.doseTenths = dose;

    const auto drop = [&dropped](const char *reason) {
        if (!dropped.empty()) {
            dropped += ", ";
        }
        dropped += reason;
    };
    if (settings.hasGrindSize()) {
        if (!caps.grindSize || !std::isfinite(settings.grindSize)) {
            drop("grind size not supported");
        } else if (tenthsOf(settings.grindSize) > tenthsOf(caps.grindSizeMax)) {
            drop("grind size out of range");
        } else {
            profile.grindSizeTenths = tenthsOf(settings.grindSize);
        }
    }
    if (settings.hasRpm()) {
        if (!caps.rpm) {
            drop("rpm not supported");
        } else if (settings.rpm > caps.rpmMax) {
            drop("rpm out of range");
        } else {
            profile.rpm = settings.rpm;
        }
    }
    return true;
}

// One decimal from tenths: 180 -> "18.0".
static std::string decimal(int tenths) {
    char text[16];
    snprintf(text, sizeof(text), "%d.%d", tenths / 10, tenths % 10);
    return text;
}

std::string buildHandshakeRequest() { return motto::buildHandshakeRequest(); }

std::string buildProfileGetRequest() { return R"({"request":{"grindProfile":{"op":"get"}}})"; }

// The unit is display text of the grinder: only the characters it accepts, at most six.
static std::string cleanUnit(const std::string &unit) {
    std::string out;
    for (const char c : unit) {
        const bool allowed = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == ' ' || c == '.' ||
                             c == '/' || c == '%' || c == '-' || c == '_';
        if (allowed && out.size() < 6) {
            out.push_back(c);
        }
    }
    return out;
}

std::string buildProfileSetRequest(const Profile &profile, bool select) {
    std::string fields = "\"op\":\"set\",\"dose\":" + decimal(std::max(profile.doseTenths, 0));
    if (profile.hasGrindSize()) {
        fields += ",\"grindSize\":" + decimal(profile.grindSizeTenths);
        const std::string unit = cleanUnit(profile.grindUnit);
        if (!unit.empty()) {
            fields += ",\"grindUnit\":\"" + unit + "\"";
        }
    }
    if (profile.hasRpm()) {
        fields += ",\"rpm\":" + std::to_string(profile.rpm);
    }
    if (select) {
        fields += ",\"select\":true";
    }
    return "{\"request\":{\"grindProfile\":{" + fields + "}}}";
}

std::string buildStartRequest(float grams) {
    return "{\"request\":{\"grindRun\":{\"op\":\"start\",\"grams\":" + decimal(std::max(tenthsOf(grams), 0)) + "}}}";
}

std::string buildStopRequest() { return R"({"request":{"grindRun":{"op":"stop"}}})"; }

std::string buildResultGetRequest() { return R"({"request":{"grindResult":{"op":"get"}}})"; }

// A JSON number, integer or fractional; strings, booleans and null are not.
static bool isNumber(JsonVariantConst value) { return value.is<double>(); }

static float clampFloat(double value, float low, float high) {
    return static_cast<float>(std::min<double>(std::max<double>(value, low), high));
}

// Section 5.2 of the protocol: how a client reads baseInfo, hostile messages included.
static Capabilities parseCapabilities(JsonVariantConst base) {
    Capabilities caps;
    if (strcmp(base["device"] | "", PROTOCOL_NAME) != 0 || !isNumber(base["proto"]) || base["proto"].as<double>() != PROTO_VERSION) {
        return caps;
    }
    caps.usable = true;
    JsonVariantConst block = base["caps"];
    if (!block.is<JsonObjectConst>()) {
        return caps; // every flag stays false, the limits stay at the protocol values
    }
    const auto flag = [&block](const char *key) { return block[key].is<bool>() && block[key].as<bool>(); };
    caps.grindByWeight = flag("grindByWeight");
    caps.profile = flag("profile");
    caps.grindSize = caps.profile && flag("grindSize");
    caps.rpm = caps.profile && flag("rpm");

    if (isNumber(block["doseMin"])) {
        caps.doseMin = clampFloat(block["doseMin"].as<double>(), DOSE_MIN_G, DOSE_MAX_G);
    }
    if (isNumber(block["doseMax"])) {
        caps.doseMax = clampFloat(block["doseMax"].as<double>(), DOSE_MIN_G, DOSE_MAX_G);
    }
    if (isNumber(block["grindSizeMax"])) {
        caps.grindSizeMax = clampFloat(block["grindSizeMax"].as<double>(), 0.0f, GRIND_SIZE_MAX);
    }
    if (isNumber(block["rpmMax"])) {
        const double rpmMax = block["rpmMax"].as<double>();
        if (rpmMax == std::floor(rpmMax)) {
            caps.rpmMax = static_cast<int>(std::min<double>(std::max<double>(rpmMax, 0.0), RPM_MAX));
        }
    }
    if (caps.doseMin > caps.doseMax) {
        caps.grindByWeight = false;
        caps.profile = false;
        caps.grindSize = false;
        caps.rpm = false;
    }
    return caps;
}

static void parseResult(JsonVariantConst data, Message &message) {
    if (!isNumber(data["seq"])) {
        return;
    }
    message.hasResult = true;
    message.result.seq = data["seq"] | 0u;
    message.result.code = data["code"] | "";
    message.result.target = data["target"] | 0.0f;
    message.result.finalWeight = data["finalWeight"] | 0.0f;
    message.result.weightSettled = data["weightSettled"] | false;
}

static void parseProfileData(JsonVariantConst data, Message &message) {
    if (!isNumber(data["dose"])) {
        return;
    }
    message.hasProfile = true;
    message.profile.doseTenths = tenthsOf(data["dose"].as<double>());
    if (isNumber(data["grindSize"])) {
        message.profile.grindSizeTenths = std::max(tenthsOf(data["grindSize"].as<double>()), 0);
        message.profile.grindUnit = data["grindUnit"] | "";
    }
    if (isNumber(data["rpm"])) {
        message.profile.rpm = std::max(static_cast<int>(std::lround(data["rpm"].as<double>())), 0);
    }
    message.changed = data["changed"] | false;
    message.selected = data["selected"] | false;
}

bool parseMessage(const std::string &json, Message &message) {
    JsonDocument doc;
    if (deserializeJson(doc, json.data(), json.size()) != DeserializationError::Ok) {
        return false;
    }

    JsonVariantConst base = doc["broadcast"]["baseInfo"];
    if (base.is<JsonObjectConst>()) {
        message.hasBaseInfo = true;
        message.caps = parseCapabilities(base);
        message.firmwareVersion = base["fwVersion"] | "";
        message.releaseVersion = base["releaseVer"] | 0u;
        message.serialNumber = base["snCode"] | "";
    }

    JsonVariantConst period = doc["broadcast"]["periodInfo"];
    if (period.is<JsonObjectConst>()) {
        message.hasPeriodInfo = true;
        PeriodInfo &info = message.period;
        info.state = parseDevState(period["devState"] | static_cast<const char *>(nullptr));
        info.weightValid = isNumber(period["weight"]);
        info.weight = info.weightValid ? period["weight"].as<float>() : 0.0f;
        info.phase = period["phase"] | "";
        info.target = isNumber(period["target"]) ? period["target"].as<float>() : -1.0f;
        info.leadInMs = isNumber(period["leadInMs"]) ? period["leadInMs"].as<int>() : -1;
        info.blocked = period["blocked"] | "";
        info.resultSeq = period["resultSeq"] | 0u;
        info.profileRev = period["profileRev"] | 0u;
    }

    JsonVariantConst resultBroadcast = doc["broadcast"]["grindResult"];
    if (resultBroadcast.is<JsonObjectConst>()) {
        parseResult(resultBroadcast, message);
        message.hasResultBroadcast = message.hasResult;
    }

    JsonVariantConst response = doc["response"];
    if (response.is<JsonObjectConst>()) {
        for (JsonPairConst entry : response.as<JsonObjectConst>()) {
            const char *name = entry.key().c_str();
            JsonVariantConst object = entry.value();
            if (!object.is<JsonObjectConst>()) {
                continue;
            }
            if (strcmp(name, "appHello") == 0) {
                message.reply = Reply::HANDSHAKE;
            } else if (strcmp(name, "grindProfile") == 0) {
                message.reply = Reply::PROFILE;
            } else if (strcmp(name, "grindRun") == 0) {
                message.reply = Reply::RUN;
            } else if (strcmp(name, "grindResult") == 0) {
                message.reply = Reply::RESULT;
            } else if (strcmp(name, "error") == 0) {
                message.reply = Reply::ERROR_OBJECT;
            } else {
                continue;
            }
            message.success = strcmp(object["result"] | "", "success") == 0;
            message.errorCode = object["error"]["code"] | "";
            message.errorMessage = object["error"]["message"] | "";
            message.errorField = object["error"]["field"] | "";
            JsonVariantConst data = object["data"];
            if (message.reply == Reply::PROFILE) {
                parseProfileData(data, message);
            } else if (message.reply == Reply::RUN) {
                message.leadInMs = isNumber(data["leadInMs"]) ? data["leadInMs"].as<int>() : -1;
                message.stopAccepted = data["accepted"] | false;
            } else if (message.reply == Reply::RESULT) {
                parseResult(data, message);
            }
            break;
        }
    }
    return true;
}

void ProfileTransfer::reset() { *this = ProfileTransfer(); }

void ProfileTransfer::want(const Profile &profile) {
    wanted = profile;
    wantedValid = profile.hasDose();
    delivered = false;
    gaveUp = false;
    attempts = 0;
    waitForStateChange = false;
}

void ProfileTransfer::clearWanted() {
    wanted = Profile();
    wantedValid = false;
    delivered = false;
    gaveUp = false;
    attempts = 0;
    waitForStateChange = false;
}

void ProfileTransfer::onPeriod(DevState newState, uint32_t profileRev, uint32_t now) {
    state = newState;
    if (!periodSeen || profileRev != lastRev) {
        // The first periodInfo of a connection counts as a change: nothing is known about the grinder's profile yet.
        periodSeen = true;
        lastRev = profileRev;
        revisionsSeen++;
        needGet = true;
        getAttempts = 0;
    }
    if (waitForStateChange && state != stateAtRefusal) {
        waitForStateChange = false;
    }
    if (hold) {
        const bool active = state == DevState::STARTING || state == DevState::GRINDING || state == DevState::DONE;
        if (active) {
            holdSawActive = true;
        } else if (holdSawActive || static_cast<uint32_t>(now - holdSince) > holdLeadInMs + START_HOLD_GRACE_MS) {
            hold = false;
        }
    }
}

ProfileTransfer::Action ProfileTransfer::next(uint32_t now) {
    if (!periodSeen || hold) {
        return Action::NONE;
    }
    if (needGet && state != DevState::UPDATING && getRetryAt.passed(now)) {
        return Action::GET;
    }
    if (!wantedValid || delivered || gaveUp || needGet) {
        return Action::NONE;
    }
    if (!acceptsProfile(state) || waitForStateChange || !retryAt.passed(now)) {
        return Action::NONE;
    }
    if (deviceKnown && deviceExists && device == wanted) {
        delivered = true; // compare-first: nothing to write
        return Action::NONE;
    }
    return Action::SET;
}

void ProfileTransfer::onSent(Action action) {
    if (action == Action::GET) {
        revisionAtGet = revisionsSeen;
    } else if (action == Action::SET) {
        sentProfile = wanted;
    }
}

void ProfileTransfer::failed(Action action, uint32_t retryAfterMs, uint32_t now) {
    if (action == Action::GET) {
        getRetryAt.set(now, retryAfterMs);
        if (++getAttempts >= PROFILE_MAX_ATTEMPTS) {
            // Go on without knowing the grinder's profile: the grinder compares first on its side as well.
            needGet = false;
            getAttempts = 0;
        }
    } else if (action == Action::SET) {
        retryAt.set(now, retryAfterMs);
        if (++attempts >= PROFILE_MAX_ATTEMPTS) {
            gaveUp = true;
        }
    }
}

void ProfileTransfer::onProfileResponse(Action action, bool success, bool exists, const Profile &profile,
                                        const std::string &errorCode, uint32_t now, bool changed) {
    if (action == Action::GET) {
        if (success || errorCode == "NOT_FOUND") {
            deviceKnown = true;
            deviceExists = success && exists;
            device = deviceExists ? profile : Profile();
            getAttempts = 0;
            needGet = revisionsSeen != revisionAtGet; // changed again while the request was out
        } else if (errorCode == "UPDATING") {
            getRetryAt.set(now, RATE_LIMIT_RETRY_MS);
        } else {
            failed(Action::GET, errorCode == "BUSY" || errorCode == "UI_BUSY" ? BUSY_RETRY_MS : RATE_LIMIT_RETRY_MS, now);
        }
        return;
    }
    if (action != Action::SET) {
        return;
    }
    if (success) {
        deviceKnown = true;
        deviceExists = true;
        device = profile;
        delivered = wantedValid && wanted == sentProfile; // a newer wish made meanwhile is still due
        attempts = 0;
        waitForStateChange = false;
        if (changed) {
            retryAt.set(now, RATE_LIMIT_RETRY_MS); // the grinder stores one change per second: a quick next wish waits
        }
        return;
    }
    if (errorCode == "NOT_READY" || errorCode == "EDIT_IN_PROGRESS" || errorCode == "COMMAND_IN_FLIGHT" ||
        errorCode == "UPDATING") {
        waitForStateChange = true;
        stateAtRefusal = state;
    } else if (errorCode == "BUSY" || errorCode == "UI_BUSY") {
        failed(Action::SET, BUSY_RETRY_MS, now);
    } else {
        failed(Action::SET, RATE_LIMIT_RETRY_MS, now); // RATE_LIMITED and everything else
    }
}

void ProfileTransfer::onTimeout(Action action, uint32_t now) { failed(action, RATE_LIMIT_RETRY_MS, now); }

void ProfileTransfer::onStartRequested(uint32_t now) {
    hold = true;
    holdSawActive = false;
    holdSince = now;
    holdLeadInMs = START_LEAD_IN_MS;
}

void ProfileTransfer::onStartAccepted(uint32_t now, uint32_t leadInMs) {
    holdSince = now;
    holdLeadInMs = leadInMs > 0 ? leadInMs : START_LEAD_IN_MS;
}

void ProfileTransfer::onStartFailed() { hold = false; }

} // namespace jgbw
