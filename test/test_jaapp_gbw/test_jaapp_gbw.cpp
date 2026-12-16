// Unit tests: jaapp-gbw (Smart Grind By Weight) protocol - framing, requests, message parsing, capability rules and the
// profile transfer queue. Host-side, no ESP32/Arduino/NimBLE runtime - pio test -e native -f test_jaapp_gbw.
//
// jgbw_vectors.json is a copy of tools/tests/jgbw_vectors.json of the Smart Grind By Weight repository (branch
// feature/jaapp-gbw, commit 3e7191c); the grinder firmware runs the same data. Copy it again when the protocol changes.

#include <unity.h>

#include <ArduinoJson.h>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "grinders/bookoo_motto_protocol.cpp"
#include "grinders/jaapp_gbw_protocol.cpp"

using namespace jgbw;
using motto::encodeFragments;
using motto::FrameReassembler;

void setUp() {}
void tearDown() {}

// ---- helpers -------------------------------------------------------------------------------------------------------

static JsonDocument vectors;

static void loadVectors() {
    const std::string here = __FILE__;
    const size_t slash = here.find_last_of("/\\");
    const std::string candidates[] = {(slash == std::string::npos ? std::string() : here.substr(0, slash + 1)) + "jgbw_vectors.json",
                                      "test/test_jaapp_gbw/jgbw_vectors.json"};
    for (const std::string &path : candidates) {
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            continue;
        }
        std::stringstream text;
        text << file.rdbuf();
        const DeserializationError error = deserializeJson(vectors, text.str());
        TEST_ASSERT_MESSAGE(error == DeserializationError::Ok, "jgbw_vectors.json does not parse");
        return;
    }
    TEST_FAIL_MESSAGE("jgbw_vectors.json not found");
}

static std::string fromHex(const char *hex) {
    std::string out;
    for (size_t i = 0; hex[i] != '\0' && hex[i + 1] != '\0'; i += 2) {
        const char pair[3] = {hex[i], hex[i + 1], '\0'};
        out.push_back(static_cast<char>(strtol(pair, nullptr, 16)));
    }
    return out;
}

static const uint8_t *bytes(const std::string &packet) { return reinterpret_cast<const uint8_t *>(packet.data()); }

static Message parse(const std::string &json) {
    Message message;
    TEST_ASSERT_TRUE_MESSAGE(parseMessage(json, message), json.c_str());
    return message;
}

static Capabilities fullCaps() {
    Capabilities caps;
    caps.usable = true;
    caps.grindByWeight = caps.profile = caps.grindSize = caps.rpm = true;
    return caps;
}

static Profile profileOf(int doseTenths, int sizeTenths = -1, int rpm = -1) {
    Profile profile;
    profile.doseTenths = doseTenths;
    profile.grindSizeTenths = sizeTenths;
    profile.rpm = rpm;
    return profile;
}

// ---- conformance vectors: framing ------------------------------------------------------------------------------------

static void test_vector_frames_encode_to_golden_bytes() {
    int checked = 0;
    for (JsonObjectConst c : vectors["frame_cases"].as<JsonArrayConst>()) {
        const std::string payload = c["payload"].as<std::string>();
        const std::vector<std::string> packets =
            encodeFragments(payload, c["sequence"].as<uint16_t>(), c["packet_len"].as<size_t>());
        JsonArrayConst expected = c["packets"].as<JsonArrayConst>();
        TEST_ASSERT_EQUAL_MESSAGE(expected.size(), packets.size(), c["name"].as<const char *>());
        for (size_t i = 0; i < packets.size(); i++) {
            TEST_ASSERT_TRUE_MESSAGE(packets[i] == fromHex(expected[i].as<const char *>()), c["name"].as<const char *>());
        }
        checked++;
    }
    TEST_ASSERT_GREATER_THAN(4, checked);
}

static void test_vector_single_packets() {
    int checked = 0;
    for (JsonObjectConst c : vectors["single_packet_cases"].as<JsonArrayConst>()) {
        const std::string outcome = c["outcome"].as<std::string>();
        if (outcome == "payload_too_large") {
            continue; // answered by the grinder only
        }
        const std::string packet = fromHex(c["packet"].as<const char *>());
        FrameReassembler reassembler;
        std::string message;
        const bool complete = reassembler.feed(bytes(packet), packet.size(), 0, message);
        TEST_ASSERT_EQUAL_MESSAGE(outcome == "complete", complete, c["name"].as<const char *>());
        if (complete) {
            TEST_ASSERT_EQUAL_STRING("{\"request\":{\"appHello\":{\"op\":\"handshake\"}}}", message.c_str());
        }
        checked++;
    }
    TEST_ASSERT_GREATER_THAN(8, checked);
}

static void test_vector_reassembly() {
    int checked = 0;
    for (JsonObjectConst c : vectors["reassembly_cases"].as<JsonArrayConst>()) {
        bool deviceOnly = false;
        for (JsonObjectConst step : c["steps"].as<JsonArrayConst>()) {
            const std::string outcome = step["outcome"] | "";
            deviceOnly = deviceOnly || outcome == "payload_too_large" || outcome == "discarded";
        }
        if (deviceOnly) {
            continue;
        }
        FrameReassembler reassembler;
        for (JsonObjectConst step : c["steps"].as<JsonArrayConst>()) {
            if (step["event"].is<const char *>()) {
                reassembler.reset(); // disconnect
                continue;
            }
            const std::string packet = fromHex(step["packet"].as<const char *>());
            std::string message;
            const bool complete = reassembler.feed(bytes(packet), packet.size(), step["t_ms"].as<uint32_t>(), message);
            const std::string outcome = step["outcome"].as<std::string>();
            TEST_ASSERT_EQUAL_MESSAGE(outcome == "complete", complete, c["name"].as<const char *>());
            if (complete) {
                TEST_ASSERT_EQUAL_STRING(step["message"].as<const char *>(), message.c_str());
            }
        }
        checked++;
    }
    TEST_ASSERT_GREATER_THAN(6, checked);
}

static void test_vector_constants_match() {
    JsonObjectConst uuids = vectors["uuids"].as<JsonObjectConst>();
    TEST_ASSERT_EQUAL_STRING(uuids["service"].as<const char *>(), SERVICE_UUID);
    TEST_ASSERT_EQUAL_STRING(uuids["rx"].as<const char *>(), RX_CHARACTERISTIC_UUID);
    TEST_ASSERT_EQUAL_STRING(uuids["tx"].as<const char *>(), TX_CHARACTERISTIC_UUID);
    TEST_ASSERT_EQUAL_STRING(vectors["protocol"].as<const char *>(), PROTOCOL_NAME);
    JsonObjectConst limits = vectors["limits"].as<JsonObjectConst>();
    TEST_ASSERT_EQUAL(limits["JGBW_PROTO_VERSION"].as<int>(), PROTO_VERSION);
    TEST_ASSERT_EQUAL(limits["JGBW_FRAME_MAGIC"].as<int>(), motto::FRAME_MAGIC);
    TEST_ASSERT_EQUAL(limits["JGBW_FRAME_VERSION"].as<int>(), motto::FRAME_VERSION);
    TEST_ASSERT_EQUAL(limits["JGBW_FRAME_HEADER_BYTES"].as<int>(), motto::FRAME_HEADER_LENGTH);
    TEST_ASSERT_EQUAL(limits["JGBW_DEFAULT_PACKET_BYTES"].as<int>(), motto::PACKET_MIN_LENGTH);
    TEST_ASSERT_EQUAL(limits["JGBW_MAX_PACKET_BYTES"].as<int>(), motto::PACKET_MAX_LENGTH);
    TEST_ASSERT_EQUAL(limits["JGBW_MAX_MESSAGE_BYTES"].as<int>(), motto::MESSAGE_MAX_LENGTH);
    TEST_ASSERT_EQUAL(limits["JGBW_REASSEMBLY_TIMEOUT_MS"].as<int>(), motto::REASSEMBLY_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_FLOAT(limits["JGBW_DOSE_MIN_G"].as<float>(), DOSE_MIN_G);
    TEST_ASSERT_EQUAL_FLOAT(limits["JGBW_DOSE_MAX_G"].as<float>(), DOSE_MAX_G);
    TEST_ASSERT_EQUAL_FLOAT(limits["JGBW_GRIND_SIZE_MAX"].as<float>(), GRIND_SIZE_MAX);
    TEST_ASSERT_EQUAL(limits["JGBW_RPM_MAX"].as<int>(), RPM_MAX);
    TEST_ASSERT_EQUAL(limits["JGBW_START_LEAD_IN_MS"].as<int>(), START_LEAD_IN_MS);
    // 1.1 s retry of RATE_LIMITED must stay above the grinder's 1 s write interval.
    TEST_ASSERT_GREATER_THAN(limits["JGBW_WRITE_MIN_INTERVAL_MS"].as<int>(), RATE_LIMIT_RETRY_MS);
}

// ---- conformance vectors: messages -----------------------------------------------------------------------------------

static void test_vector_base_info_capabilities() {
    for (JsonObjectConst c : vectors["baseinfo_cases"].as<JsonArrayConst>()) {
        const char *name = c["name"].as<const char *>();
        const Message message = parse(c["message"].as<std::string>());
        TEST_ASSERT_TRUE_MESSAGE(message.hasBaseInfo, name);
        JsonObjectConst expect = c["expect"].as<JsonObjectConst>();
        TEST_ASSERT_EQUAL_MESSAGE(expect["usable"].as<bool>(), message.caps.usable, name);
        if (!expect["usable"].as<bool>()) {
            TEST_ASSERT_FALSE_MESSAGE(message.caps.grindByWeight || message.caps.profile || message.caps.grindSize || message.caps.rpm,
                                      name);
            continue;
        }
        TEST_ASSERT_EQUAL_MESSAGE(expect["grindByWeight"].as<bool>(), message.caps.grindByWeight, name);
        TEST_ASSERT_EQUAL_MESSAGE(expect["profile"].as<bool>(), message.caps.profile, name);
        TEST_ASSERT_EQUAL_MESSAGE(expect["grindSize"].as<bool>(), message.caps.grindSize, name);
        TEST_ASSERT_EQUAL_MESSAGE(expect["rpm"].as<bool>(), message.caps.rpm, name);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, expect["doseMin"].as<float>(), message.caps.doseMin, name);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, expect["doseMax"].as<float>(), message.caps.doseMax, name);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, expect["grindSizeMax"].as<float>(), message.caps.grindSizeMax, name);
        TEST_ASSERT_EQUAL_MESSAGE(expect["rpmMax"].as<int>(), message.caps.rpmMax, name);
    }
}

static void test_vector_period_info() {
    int checked = 0;
    for (JsonObjectConst c : vectors["period_cases"].as<JsonArrayConst>()) {
        const char *name = c["name"].as<const char *>();
        JsonDocument raw;
        TEST_ASSERT_TRUE(deserializeJson(raw, c["message"].as<std::string>()) == DeserializationError::Ok);
        JsonObjectConst expect = raw["broadcast"]["periodInfo"].as<JsonObjectConst>();
        const Message message = parse(c["message"].as<std::string>());
        TEST_ASSERT_TRUE_MESSAGE(message.hasPeriodInfo, name);
        const PeriodInfo &period = message.period;
        TEST_ASSERT_TRUE_MESSAGE(parseDevState(expect["devState"].as<const char *>()) == period.state, name);
        TEST_ASSERT_EQUAL_MESSAGE(!expect["weight"].isNull(), period.weightValid, name);
        if (period.weightValid) {
            TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, expect["weight"].as<float>(), period.weight, name);
        }
        TEST_ASSERT_EQUAL_STRING_MESSAGE(expect["phase"] | "", period.phase.c_str(), name);
        TEST_ASSERT_EQUAL_STRING_MESSAGE(expect["blocked"] | "", period.blocked.c_str(), name);
        TEST_ASSERT_EQUAL_MESSAGE(expect["resultSeq"].as<uint32_t>(), period.resultSeq, name);
        TEST_ASSERT_EQUAL_MESSAGE(expect["profileRev"].as<uint32_t>(), period.profileRev, name);
        TEST_ASSERT_EQUAL_MESSAGE(expect["leadInMs"] | -1, period.leadInMs, name);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, expect["target"] | -1.0f, period.target, name);
        checked++;
    }
    TEST_ASSERT_GREATER_THAN(10, checked);
}

static void test_vector_result_broadcasts() {
    for (JsonObjectConst c : vectors["result_broadcasts"].as<JsonArrayConst>()) {
        const char *name = c["name"].as<const char *>();
        JsonDocument raw;
        TEST_ASSERT_TRUE(deserializeJson(raw, c["message"].as<std::string>()) == DeserializationError::Ok);
        JsonObjectConst expect = raw["broadcast"]["grindResult"].as<JsonObjectConst>();
        const Message message = parse(c["message"].as<std::string>());
        TEST_ASSERT_TRUE_MESSAGE(message.hasResultBroadcast, name);
        TEST_ASSERT_EQUAL_MESSAGE(expect["seq"].as<uint32_t>(), message.result.seq, name);
        TEST_ASSERT_EQUAL_STRING_MESSAGE(expect["code"].as<const char *>(), message.result.code.c_str(), name);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, expect["target"].as<float>(), message.result.target, name);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, expect["finalWeight"].as<float>(), message.result.finalWeight, name);
        TEST_ASSERT_EQUAL_MESSAGE(expect["weightSettled"].as<bool>(), message.result.weightSettled, name);
    }
}

static Reply replyOf(const char *objectName) {
    const std::string name = objectName;
    if (name == "appHello")
        return Reply::HANDSHAKE;
    if (name == "grindProfile")
        return Reply::PROFILE;
    if (name == "grindRun")
        return Reply::RUN;
    if (name == "grindResult")
        return Reply::RESULT;
    if (name == "error")
        return Reply::ERROR_OBJECT;
    return Reply::NONE;
}

// Every response of the pairs: object, success or failure, error code and field, and the data a client reads.
static void test_vector_responses_parse() {
    int responses = 0, failures = 0, profiles = 0;
    for (JsonObjectConst pair : vectors["pairs"].as<JsonArrayConst>()) {
        const char *name = pair["name"].as<const char *>();
        for (JsonVariantConst broadcast : pair["broadcasts"].as<JsonArrayConst>()) {
            const Message message = parse(broadcast.as<std::string>());
            TEST_ASSERT_TRUE_MESSAGE(message.hasBaseInfo || message.hasPeriodInfo || message.hasResultBroadcast, name);
        }
        if (pair["response"].isNull()) {
            continue;
        }
        JsonDocument raw;
        TEST_ASSERT_TRUE(deserializeJson(raw, pair["response"].as<std::string>()) == DeserializationError::Ok);
        JsonPairConst entry = *raw["response"].as<JsonObjectConst>().begin();
        JsonObjectConst object = entry.value().as<JsonObjectConst>();
        const Message message = parse(pair["response"].as<std::string>());
        responses++;
        TEST_ASSERT_TRUE_MESSAGE(replyOf(entry.key().c_str()) == message.reply, name);
        const bool success = strcmp(object["result"].as<const char *>(), "success") == 0;
        TEST_ASSERT_EQUAL_MESSAGE(success, message.success, name);
        if (!success) {
            failures++;
            TEST_ASSERT_EQUAL_STRING_MESSAGE(object["error"]["code"].as<const char *>(), message.errorCode.c_str(), name);
            TEST_ASSERT_EQUAL_STRING_MESSAGE(object["error"]["field"] | "", message.errorField.c_str(), name);
            continue;
        }
        JsonObjectConst data = object["data"].as<JsonObjectConst>();
        if (message.reply == Reply::PROFILE) {
            profiles++;
            TEST_ASSERT_TRUE_MESSAGE(message.hasProfile, name);
            TEST_ASSERT_EQUAL_MESSAGE(std::lround(data["dose"].as<double>() * 10.0), message.profile.doseTenths, name);
            TEST_ASSERT_EQUAL_MESSAGE(data["grindSize"].isNull() ? -1 : std::lround(data["grindSize"].as<double>() * 10.0),
                                      message.profile.grindSizeTenths, name);
            TEST_ASSERT_EQUAL_MESSAGE(data["rpm"].isNull() ? -1 : data["rpm"].as<int>(), message.profile.rpm, name);
            TEST_ASSERT_EQUAL_STRING_MESSAGE(data["grindUnit"] | "", message.profile.grindUnit.c_str(), name);
            TEST_ASSERT_EQUAL_MESSAGE(data["changed"] | false, message.changed, name);
            TEST_ASSERT_EQUAL_MESSAGE(data["selected"] | false, message.selected, name);
        } else if (message.reply == Reply::RUN) {
            TEST_ASSERT_EQUAL_MESSAGE(data["leadInMs"] | -1, message.leadInMs, name);
            TEST_ASSERT_EQUAL_MESSAGE(data["accepted"] | false, message.stopAccepted, name);
        } else if (message.reply == Reply::RESULT) {
            TEST_ASSERT_TRUE_MESSAGE(message.hasResult, name);
            TEST_ASSERT_EQUAL_MESSAGE(data["seq"].as<uint32_t>(), message.result.seq, name);
        }
    }
    TEST_ASSERT_GREATER_THAN(100, responses);
    TEST_ASSERT_GREATER_THAN(60, failures);
    TEST_ASSERT_GREATER_THAN(10, profiles);
}

// The requests the client builds are byte-identical to the vectors' requests wherever the vector uses the canonical form.
static void test_vector_requests_match_builders() {
    int exact = 0, sets = 0, starts = 0, stops = 0, gets = 0;
    for (JsonObjectConst pair : vectors["pairs"].as<JsonArrayConst>()) {
        const std::string request = pair["request"].as<std::string>();
        JsonDocument raw;
        if (deserializeJson(raw, request) != DeserializationError::Ok || pair["response"].isNull()) {
            continue;
        }
        if (strstr(pair["response"].as<const char *>(), "\"result\":\"success\"") == nullptr) {
            continue;
        }
        JsonObjectConst object = raw["request"].as<JsonObjectConst>().begin()->value().as<JsonObjectConst>();
        const std::string op = object["op"] | "";
        std::string built;
        if (raw["request"]["grindProfile"].is<JsonObjectConst>() && op == "set") {
            Profile profile;
            profile.doseTenths = std::lround(object["dose"].as<double>() * 10.0);
            if (object["grindSize"].is<double>()) {
                profile.grindSizeTenths = std::lround(object["grindSize"].as<double>() * 10.0);
                profile.grindUnit = object["grindUnit"] | "";
            }
            if (object["rpm"].is<double>()) {
                profile.rpm = object["rpm"].as<int>();
            }
            built = buildProfileSetRequest(profile, object["select"] | false);
            sets++;
        } else if (raw["request"]["grindProfile"].is<JsonObjectConst>() && op == "get") {
            built = buildProfileGetRequest();
            gets++;
        } else if (raw["request"]["grindRun"].is<JsonObjectConst>() && op == "start") {
            built = buildStartRequest(object["grams"].as<float>());
            starts++;
        } else if (raw["request"]["grindRun"].is<JsonObjectConst>() && op == "stop") {
            built = buildStopRequest();
            stops++;
        } else if (raw["request"]["grindResult"].is<JsonObjectConst>() && op == "get") {
            built = buildResultGetRequest();
        } else {
            continue;
        }
        // The builder output is valid and says the same; where the vector is canonical it is the same bytes.
        JsonDocument builtDoc;
        TEST_ASSERT_TRUE_MESSAGE(deserializeJson(builtDoc, built) == DeserializationError::Ok, built.c_str());
        if (built == request) {
            exact++;
        } else {
            // Only a number written in a non-canonical way (18, 18.04, 600.0) may differ: same values within rounding.
            JsonObjectConst sent = builtDoc["request"].as<JsonObjectConst>().begin()->value().as<JsonObjectConst>();
            for (const char *key : {"dose", "grindSize", "rpm", "grams"}) {
                TEST_ASSERT_EQUAL_MESSAGE(object[key].is<double>(), sent[key].is<double>(), request.c_str());
                if (object[key].is<double>()) {
                    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.051f, object[key].as<float>(), sent[key].as<float>(), request.c_str());
                }
            }
            TEST_ASSERT_EQUAL_MESSAGE(object["select"] | false, sent["select"] | false, request.c_str());
        }
    }
    TEST_ASSERT_GREATER_THAN(10, exact);
    TEST_ASSERT_GREATER_THAN(5, sets);
    TEST_ASSERT_GREATER_THAN(2, starts);
    TEST_ASSERT_GREATER_THAN(0, stops);
    TEST_ASSERT_GREATER_THAN(0, gets);
}

// ---- requests --------------------------------------------------------------------------------------------------------

static void test_handshake_matches_motto() {
    TEST_ASSERT_EQUAL_STRING("{\"request\":{\"appHello\":{\"op\":\"handshake\"}}}", buildHandshakeRequest().c_str());
}

static void test_profile_set_request_shapes() {
    TEST_ASSERT_EQUAL_STRING("{\"request\":{\"grindProfile\":{\"op\":\"set\",\"dose\":18.0}}}",
                             buildProfileSetRequest(profileOf(180), false).c_str());
    TEST_ASSERT_EQUAL_STRING("{\"request\":{\"grindProfile\":{\"op\":\"set\",\"dose\":18.5,\"rpm\":600,\"select\":true}}}",
                             buildProfileSetRequest(profileOf(185, -1, 600), true).c_str());
    TEST_ASSERT_EQUAL_STRING(
        "{\"request\":{\"grindProfile\":{\"op\":\"set\",\"dose\":60.0,\"grindSize\":0.5,\"rpm\":0,\"select\":true}}}",
        buildProfileSetRequest(profileOf(600, 5, 0), true).c_str());
    Profile withUnit = profileOf(180, 145, 600);
    withUnit.grindUnit = "um";
    TEST_ASSERT_EQUAL_STRING(
        "{\"request\":{\"grindProfile\":{\"op\":\"set\",\"dose\":18.0,\"grindSize\":14.5,\"grindUnit\":\"um\",\"rpm\":600}}}",
        buildProfileSetRequest(withUnit, false).c_str());
}

static void test_profile_set_request_keeps_the_unit_safe() {
    Profile profile = profileOf(180, 145);
    profile.grindUnit = "\"x\\\n unit-too-long";
    const std::string json = buildProfileSetRequest(profile, false);
    JsonDocument doc;
    TEST_ASSERT_TRUE(deserializeJson(doc, json) == DeserializationError::Ok);
    TEST_ASSERT_TRUE(strlen(doc["request"]["grindProfile"]["grindUnit"] | "") <= 6);
    // A unit without a size is not sent at all.
    Profile noSize = profileOf(180);
    noSize.grindUnit = "um";
    TEST_ASSERT_NULL(strstr(buildProfileSetRequest(noSize, false).c_str(), "grindUnit"));
}

static void test_start_stop_and_result_requests() {
    TEST_ASSERT_EQUAL_STRING("{\"request\":{\"grindRun\":{\"op\":\"start\",\"grams\":18.0}}}", buildStartRequest(18.0f).c_str());
    TEST_ASSERT_EQUAL_STRING("{\"request\":{\"grindRun\":{\"op\":\"start\",\"grams\":18.5}}}", buildStartRequest(18.5f).c_str());
    TEST_ASSERT_EQUAL_STRING("{\"request\":{\"grindRun\":{\"op\":\"start\",\"grams\":60.0}}}", buildStartRequest(60.0f).c_str());
    TEST_ASSERT_EQUAL_STRING("{\"request\":{\"grindRun\":{\"op\":\"stop\"}}}", buildStopRequest().c_str());
    TEST_ASSERT_EQUAL_STRING("{\"request\":{\"grindResult\":{\"op\":\"get\"}}}", buildResultGetRequest().c_str());
    TEST_ASSERT_EQUAL_STRING("{\"request\":{\"grindProfile\":{\"op\":\"get\"}}}", buildProfileGetRequest().c_str());
}

static void test_requests_fit_one_request() {
    Profile profile = profileOf(600, 9999, 9999);
    profile.grindUnit = "abcdef";
    TEST_ASSERT_LESS_THAN(512, buildProfileSetRequest(profile, true).size());
}

// ---- capabilities and name -------------------------------------------------------------------------------------------

static void test_device_name_matching() {
    TEST_ASSERT_TRUE(matchesDeviceName("jaapp-gbw"));
    TEST_ASSERT_TRUE(matchesDeviceName("jaapp-gbw-2"));
    TEST_ASSERT_FALSE(matchesDeviceName("GrindByWeight")); // old firmware, other protocol
    TEST_ASSERT_FALSE(matchesDeviceName("BOOKOO MT80 1234abcd"));
    TEST_ASSERT_FALSE(matchesDeviceName("Jaapp-GBW"));
    TEST_ASSERT_FALSE(matchesDeviceName("jaapp"));
    TEST_ASSERT_FALSE(matchesDeviceName(""));
}

static void test_capabilities_are_false_without_base_info() {
    const Capabilities caps;
    TEST_ASSERT_FALSE(caps.usable || caps.grindByWeight || caps.profile || caps.grindSize || caps.rpm);
    // A periodInfo alone says nothing about capabilities.
    const Message message = parse(R"({"broadcast":{"periodInfo":{"devState":"IDLE","weight":0.0,"blocked":null,"resultSeq":0,"profileRev":0}}})");
    TEST_ASSERT_FALSE(message.hasBaseInfo);
    TEST_ASSERT_FALSE(message.caps.usable);
}

static void test_capabilities_for_another_device_or_flag_false() {
    const Message other = parse(R"({"broadcast":{"baseInfo":{"device":"other","proto":1,"caps":{"grindByWeight":true,"profile":true}}}})");
    TEST_ASSERT_FALSE(other.caps.usable);
    TEST_ASSERT_FALSE(other.caps.grindByWeight);
    const Message off = parse(R"({"broadcast":{"baseInfo":{"device":"jaapp-gbw","proto":1,"caps":{"grindByWeight":false,"profile":true,"grindSize":true,"rpm":false}}}})");
    TEST_ASSERT_TRUE(off.caps.usable);
    TEST_ASSERT_FALSE(off.caps.grindByWeight);
    TEST_ASSERT_TRUE(off.caps.profile);
    TEST_ASSERT_TRUE(off.caps.grindSize);
    TEST_ASSERT_FALSE(off.caps.rpm);
}

static void test_dev_state_mapping() {
    TEST_ASSERT_TRUE(DevState::IDLE == parseDevState("IDLE"));
    TEST_ASSERT_TRUE(DevState::STARTING == parseDevState("STARTING"));
    TEST_ASSERT_TRUE(DevState::DONE == parseDevState("DONE"));
    TEST_ASSERT_TRUE(DevState::UNKNOWN == parseDevState("FUTURE_STATE"));
    TEST_ASSERT_TRUE(DevState::UNKNOWN == parseDevState("idle")); // case-sensitive
    TEST_ASSERT_TRUE(DevState::UNKNOWN == parseDevState(nullptr));
    TEST_ASSERT_TRUE(GrinderState::IDLE == toGrinderState(DevState::IDLE));
    TEST_ASSERT_TRUE(GrinderState::GRINDING == toGrinderState(DevState::GRINDING));
    TEST_ASSERT_TRUE(GrinderState::BUSY == toGrinderState(DevState::STARTING));
    TEST_ASSERT_TRUE(GrinderState::BUSY == toGrinderState(DevState::SETTING));
    TEST_ASSERT_TRUE(GrinderState::BUSY == toGrinderState(DevState::DONE));
    TEST_ASSERT_TRUE(GrinderState::UNKNOWN == toGrinderState(DevState::UNKNOWN));
}

static void test_dev_state_name_round_trips() {
    const DevState all[] = {DevState::UNKNOWN, DevState::IDLE,    DevState::STARTING, DevState::GRINDING,
                            DevState::DONE,    DevState::SETTING, DevState::UPDATING, DevState::WARNING};
    for (DevState state : all) {
        TEST_ASSERT_TRUE(state == parseDevState(devStateName(state)));
    }
    TEST_ASSERT_EQUAL_STRING("IDLE", devStateName(DevState::IDLE));
    TEST_ASSERT_EQUAL_STRING("STARTING", devStateName(DevState::STARTING));
    TEST_ASSERT_EQUAL_STRING("GRINDING", devStateName(DevState::GRINDING));
    TEST_ASSERT_EQUAL_STRING("DONE", devStateName(DevState::DONE));
    TEST_ASSERT_EQUAL_STRING("SETTING", devStateName(DevState::SETTING));
    TEST_ASSERT_EQUAL_STRING("UPDATING", devStateName(DevState::UPDATING));
    TEST_ASSERT_EQUAL_STRING("WARNING", devStateName(DevState::WARNING));
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", devStateName(DevState::UNKNOWN));
    // An unknown wire string ends up as "UNKNOWN", never echoed.
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", devStateName(parseDevState("FUTURE_STATE")));
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", devStateName(parseDevState(nullptr)));
    TEST_ASSERT_EQUAL_STRING("UNKNOWN", devStateName(static_cast<DevState>(200)));
}

static void test_parse_tolerates_unknown_and_invalid_input() {
    Message message;
    TEST_ASSERT_FALSE(parseMessage("not json", message));
    TEST_ASSERT_TRUE(parseMessage("{}", message));
    TEST_ASSERT_TRUE(Reply::NONE == message.reply);
    const Message unknown = parse(R"({"broadcast":{"periodInfo":{"devState":"HOVERING","phase":"NEW_PHASE","future":1,"profileRev":4}}})");
    TEST_ASSERT_TRUE(unknown.hasPeriodInfo);
    TEST_ASSERT_TRUE(DevState::UNKNOWN == unknown.period.state);
    TEST_ASSERT_EQUAL_STRING("NEW_PHASE", unknown.period.phase.c_str());
    TEST_ASSERT_FALSE(unknown.period.weightValid);
    const Message started = parse(R"({"response":{"grindRun":{"result":"success","data":{"leadInMs":3000}}}})");
    TEST_ASSERT_TRUE(Reply::RUN == started.reply);
    TEST_ASSERT_TRUE(started.success);
    TEST_ASSERT_EQUAL(3000, started.leadInMs);
    TEST_ASSERT_FALSE(started.stopAccepted);
}

// ---- profile from a recipe -------------------------------------------------------------------------------------------

static void test_profile_from_settings_dose_only() {
    GrinderSettings settings;
    settings.dose = 18.0f;
    Profile profile;
    std::string dropped;
    TEST_ASSERT_TRUE(profileFromSettings(settings, fullCaps(), profile, dropped));
    TEST_ASSERT_EQUAL(180, profile.doseTenths);
    TEST_ASSERT_FALSE(profile.hasGrindSize());
    TEST_ASSERT_FALSE(profile.hasRpm());
    TEST_ASSERT_TRUE(dropped.empty());
}

static void test_profile_from_settings_full() {
    GrinderSettings settings;
    settings.dose = 20.0f;
    settings.grindSize = 15.0f;
    settings.rpm = 600;
    settings.feedRpm = 40; // the grinder has no feed rpm: never part of the profile
    Profile profile;
    std::string dropped;
    TEST_ASSERT_TRUE(profileFromSettings(settings, fullCaps(), profile, dropped));
    TEST_ASSERT_EQUAL(200, profile.doseTenths);
    TEST_ASSERT_EQUAL(150, profile.grindSizeTenths);
    TEST_ASSERT_EQUAL(600, profile.rpm);
    TEST_ASSERT_TRUE(dropped.empty());
}

static void test_profile_from_settings_dose_outside_range_sends_nothing() {
    Profile profile;
    std::string dropped;
    GrinderSettings low;
    low.dose = 4.9f;
    TEST_ASSERT_FALSE(profileFromSettings(low, fullCaps(), profile, dropped));
    TEST_ASSERT_FALSE(dropped.empty());
    GrinderSettings high;
    high.dose = 61.0f;
    high.rpm = 600;
    TEST_ASSERT_FALSE(profileFromSettings(high, fullCaps(), profile, dropped));
    GrinderSettings edgeLow;
    edgeLow.dose = 5.0f;
    TEST_ASSERT_TRUE(profileFromSettings(edgeLow, fullCaps(), profile, dropped));
    TEST_ASSERT_EQUAL(50, profile.doseTenths);
    GrinderSettings edgeHigh;
    edgeHigh.dose = 60.0f;
    TEST_ASSERT_TRUE(profileFromSettings(edgeHigh, fullCaps(), profile, dropped));
    TEST_ASSERT_EQUAL(600, profile.doseTenths);
}

static void test_profile_from_settings_without_dose() {
    GrinderSettings settings;
    settings.rpm = 600;
    settings.grindSize = 15.0f;
    Profile profile;
    std::string dropped;
    TEST_ASSERT_FALSE(profileFromSettings(settings, fullCaps(), profile, dropped));
}

static void test_profile_from_settings_drops_fields_without_flag_or_outside_limit() {
    GrinderSettings settings;
    settings.dose = 18.0f;
    settings.rpm = 10000;
    settings.grindSize = 1000.0f;
    Profile profile;
    std::string dropped;
    TEST_ASSERT_TRUE(profileFromSettings(settings, fullCaps(), profile, dropped)); // the dose still goes
    TEST_ASSERT_EQUAL(180, profile.doseTenths);
    TEST_ASSERT_FALSE(profile.hasRpm());
    TEST_ASSERT_FALSE(profile.hasGrindSize());
    TEST_ASSERT_NOT_NULL(strstr(dropped.c_str(), "rpm"));
    TEST_ASSERT_NOT_NULL(strstr(dropped.c_str(), "grind size"));

    Capabilities noFlags = fullCaps();
    noFlags.rpm = false;
    noFlags.grindSize = false;
    settings.rpm = 600;
    settings.grindSize = 15.0f;
    TEST_ASSERT_TRUE(profileFromSettings(settings, noFlags, profile, dropped));
    TEST_ASSERT_EQUAL(180, profile.doseTenths);
    TEST_ASSERT_FALSE(profile.hasRpm());
    TEST_ASSERT_FALSE(profile.hasGrindSize());

    Capabilities narrow = fullCaps();
    narrow.rpmMax = 600;
    narrow.grindSizeMax = 20.0f;
    TEST_ASSERT_TRUE(profileFromSettings(settings, narrow, profile, dropped));
    TEST_ASSERT_EQUAL(600, profile.rpm);
    TEST_ASSERT_EQUAL(150, profile.grindSizeTenths);
    settings.rpm = 601;
    TEST_ASSERT_TRUE(profileFromSettings(settings, narrow, profile, dropped));
    TEST_ASSERT_FALSE(profile.hasRpm());
}

static void test_profile_from_settings_needs_profile_capability() {
    Capabilities caps = fullCaps();
    caps.profile = false;
    GrinderSettings settings;
    settings.dose = 18.0f;
    Profile profile;
    std::string dropped;
    TEST_ASSERT_FALSE(profileFromSettings(settings, caps, profile, dropped));
    TEST_ASSERT_FALSE(profileFromSettings(settings, Capabilities(), profile, dropped));
}

// ---- profile transfer ------------------------------------------------------------------------------------------------

using Action = ProfileTransfer::Action;

// A transfer that has seen its first periodInfo in IDLE and read the grinder's profile (none stored).
static ProfileTransfer readyTransfer(uint32_t now = 0) {
    ProfileTransfer transfer;
    transfer.onPeriod(DevState::IDLE, 0, now);
    TEST_ASSERT_TRUE(Action::GET == transfer.next(now));
    transfer.onSent(Action::GET);
    transfer.onProfileResponse(Action::GET, false, false, Profile(), "NOT_FOUND", now);
    return transfer;
}

static void test_transfer_reads_the_grinder_before_writing() {
    ProfileTransfer transfer;
    transfer.want(profileOf(180));
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(0)); // no periodInfo yet
    transfer.onPeriod(DevState::IDLE, 7, 0);
    TEST_ASSERT_TRUE(Action::GET == transfer.next(0));
    transfer.onSent(Action::GET);
    transfer.onProfileResponse(Action::GET, true, true, profileOf(150, 100, 120), "", 10);
    TEST_ASSERT_TRUE(transfer.isDeviceKnown());
    TEST_ASSERT_TRUE(Action::SET == transfer.next(10));
    transfer.onSent(Action::SET);
    transfer.onProfileResponse(Action::SET, true, true, profileOf(180), "", 20);
    TEST_ASSERT_TRUE(transfer.isDelivered());
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(20));
}

static void test_transfer_compare_first_sends_nothing_when_equal() {
    ProfileTransfer transfer;
    transfer.want(profileOf(180, 145, 600));
    transfer.onPeriod(DevState::IDLE, 0, 0);
    transfer.onSent(transfer.next(0));
    transfer.onProfileResponse(Action::GET, true, true, profileOf(180, 145, 600), "", 0);
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(0));
    TEST_ASSERT_TRUE(transfer.isDelivered());
    // A repeat of the same wish after delivery is compared again, still nothing to send.
    transfer.want(profileOf(180, 145, 600));
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(5));
}

static void test_transfer_differs_in_a_cleared_field() {
    // Replace semantics: the grinder holds size and rpm, the wish has none: that is a difference.
    ProfileTransfer transfer;
    transfer.want(profileOf(200));
    transfer.onPeriod(DevState::IDLE, 0, 0);
    transfer.onSent(transfer.next(0));
    transfer.onProfileResponse(Action::GET, true, true, profileOf(200, 145, 600), "", 0);
    TEST_ASSERT_TRUE(Action::SET == transfer.next(0));
}

static void test_transfer_waits_for_an_accepting_state() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    const DevState refusing[] = {DevState::STARTING, DevState::GRINDING, DevState::DONE, DevState::UPDATING, DevState::UNKNOWN};
    for (const DevState state : refusing) {
        transfer.onPeriod(state, 0, 100);
        TEST_ASSERT_TRUE(Action::NONE == transfer.next(100));
    }
    const DevState accepting[] = {DevState::IDLE, DevState::WARNING, DevState::SETTING};
    for (const DevState state : accepting) {
        transfer.onPeriod(state, 0, 200);
        TEST_ASSERT_TRUE(Action::SET == transfer.next(200));
    }
}

static void test_transfer_rate_limited_retries_after_1100_ms_up_to_3_times() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    uint32_t now = 1000;
    for (int attempt = 1; attempt <= 3; attempt++) {
        TEST_ASSERT_TRUE(Action::SET == transfer.next(now));
        transfer.onSent(Action::SET);
        transfer.onProfileResponse(Action::SET, false, false, Profile(), "RATE_LIMITED", now);
        TEST_ASSERT_TRUE(Action::NONE == transfer.next(now + 1099));
        if (attempt < 3) {
            now += 1100;
        }
    }
    TEST_ASSERT_TRUE(transfer.hasGivenUp());
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(now + 100000));
    // The next trigger starts over.
    transfer.want(profileOf(181));
    TEST_ASSERT_FALSE(transfer.hasGivenUp());
    TEST_ASSERT_TRUE(Action::SET == transfer.next(now + 100000));
}

static void test_transfer_rate_limited_then_success() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onSent(transfer.next(0));
    transfer.onProfileResponse(Action::SET, false, false, Profile(), "RATE_LIMITED", 0);
    TEST_ASSERT_TRUE(Action::SET == transfer.next(1100));
    transfer.onSent(Action::SET);
    transfer.onProfileResponse(Action::SET, true, true, profileOf(180), "", 1100);
    TEST_ASSERT_TRUE(transfer.isDelivered());
    TEST_ASSERT_FALSE(transfer.hasGivenUp());
}

static void test_transfer_state_refusals_wait_for_a_state_change_without_counting() {
    const char *codes[] = {"NOT_READY", "EDIT_IN_PROGRESS", "COMMAND_IN_FLIGHT", "UPDATING"};
    for (const char *code : codes) {
        ProfileTransfer transfer = readyTransfer();
        transfer.want(profileOf(180));
        transfer.onPeriod(DevState::SETTING, 0, 0);
        for (int round = 0; round < 5; round++) { // far more than 3 refusals: none counts
            TEST_ASSERT_TRUE_MESSAGE(Action::SET == transfer.next(round * 10000), code);
            transfer.onSent(Action::SET);
            transfer.onProfileResponse(Action::SET, false, false, Profile(), code, round * 10000);
            // Same state, however long: no retry.
            transfer.onPeriod(DevState::SETTING, 0, round * 10000 + 5000);
            TEST_ASSERT_TRUE_MESSAGE(Action::NONE == transfer.next(round * 10000 + 5000), code);
            TEST_ASSERT_FALSE(transfer.hasGivenUp());
            // The state changes: the transfer goes on.
            transfer.onPeriod(DevState::IDLE, 0, round * 10000 + 6000);
            transfer.onPeriod(DevState::SETTING, 0, round * 10000 + 6100);
        }
        TEST_ASSERT_TRUE_MESSAGE(Action::SET == transfer.next(100000), code);
    }
}

static void test_transfer_edit_screen_then_back_to_ready() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onPeriod(DevState::SETTING, 0, 0); // the user edits
    transfer.onSent(transfer.next(0));
    transfer.onProfileResponse(Action::SET, false, false, Profile(), "EDIT_IN_PROGRESS", 0);
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(3000));
    transfer.onPeriod(DevState::IDLE, 0, 3100); // back on READY
    TEST_ASSERT_TRUE(Action::SET == transfer.next(3100));
}

static void test_transfer_busy_and_ui_busy_retry_shortly() {
    const char *codes[] = {"BUSY", "UI_BUSY"};
    for (const char *code : codes) {
        ProfileTransfer transfer = readyTransfer();
        transfer.want(profileOf(180));
        transfer.onSent(transfer.next(0));
        transfer.onProfileResponse(Action::SET, false, false, Profile(), code, 0);
        TEST_ASSERT_TRUE_MESSAGE(Action::NONE == transfer.next(BUSY_RETRY_MS - 1), code);
        TEST_ASSERT_TRUE_MESSAGE(Action::SET == transfer.next(BUSY_RETRY_MS), code);
        TEST_ASSERT_LESS_THAN(RATE_LIMIT_RETRY_MS, BUSY_RETRY_MS);
    }
}

static void test_transfer_other_failures_stop_after_three_attempts() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    uint32_t now = 0;
    for (int attempt = 0; attempt < 3; attempt++) {
        TEST_ASSERT_TRUE(Action::SET == transfer.next(now));
        transfer.onSent(Action::SET);
        transfer.onProfileResponse(Action::SET, false, false, Profile(), "STORE_FAILED", now);
        now += RATE_LIMIT_RETRY_MS;
    }
    TEST_ASSERT_TRUE(transfer.hasGivenUp());
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(now + 60000));
}

static void test_transfer_timeout_counts_as_an_attempt() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    for (int attempt = 0; attempt < 3; attempt++) {
        const uint32_t now = attempt * 10000;
        TEST_ASSERT_TRUE(Action::SET == transfer.next(now));
        transfer.onSent(Action::SET);
        transfer.onTimeout(Action::SET, now + RESPONSE_TIMEOUT_MS);
    }
    TEST_ASSERT_TRUE(transfer.hasGivenUp());
}

static void test_transfer_latest_wish_wins() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.want(profileOf(200, 150, 600)); // two quick saves coalesce before anything is sent
    TEST_ASSERT_TRUE(Action::SET == transfer.next(0));
    TEST_ASSERT_TRUE(profileOf(200, 150, 600) == transfer.getWanted());
    transfer.onSent(Action::SET);
    // A newer wish while the set is in flight is compared against the answer, not lost.
    transfer.want(profileOf(210));
    transfer.onProfileResponse(Action::SET, true, true, profileOf(200, 150, 600), "", 10);
    TEST_ASSERT_FALSE(transfer.isDelivered()); // the answer belongs to the older wish
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(10)); // the grinder stores one change per second
    TEST_ASSERT_TRUE(Action::SET == transfer.next(10 + RATE_LIMIT_RETRY_MS));
    TEST_ASSERT_TRUE(profileOf(210) == transfer.getWanted());
}

static void test_transfer_profile_rev_rereads_but_never_repushes() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onSent(transfer.next(0));
    transfer.onProfileResponse(Action::SET, true, true, profileOf(180), "", 0);
    TEST_ASSERT_TRUE(transfer.isDelivered());

    // The user edits the dose on the grinder: profileRev moves.
    transfer.onPeriod(DevState::IDLE, 1, 5000);
    TEST_ASSERT_TRUE(Action::GET == transfer.next(5000));
    transfer.onSent(Action::GET);
    transfer.onProfileResponse(Action::GET, true, true, profileOf(190), "", 5000);
    TEST_ASSERT_EQUAL(190, transfer.getDeviceProfile().doseTenths);
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(5000)); // no write over the user's edit
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(60000));

    // Only the next selection of a profile pushes again.
    transfer.want(profileOf(180));
    TEST_ASSERT_TRUE(Action::SET == transfer.next(60000));
}

static void test_transfer_profile_rev_change_while_get_in_flight_reads_again() {
    ProfileTransfer transfer;
    transfer.onPeriod(DevState::IDLE, 0, 0);
    transfer.onSent(transfer.next(0));
    transfer.onPeriod(DevState::IDLE, 1, 100); // changed while the answer is on its way
    transfer.onProfileResponse(Action::GET, true, true, profileOf(150), "", 150);
    TEST_ASSERT_TRUE(Action::GET == transfer.next(150));
}

static void test_transfer_get_not_found_then_set() {
    ProfileTransfer transfer;
    transfer.want(profileOf(180));
    transfer.onPeriod(DevState::IDLE, 0, 0);
    transfer.onSent(transfer.next(0));
    transfer.onProfileResponse(Action::GET, false, false, Profile(), "NOT_FOUND", 0);
    TEST_ASSERT_TRUE(transfer.isDeviceKnown());
    TEST_ASSERT_FALSE(transfer.deviceHasProfile());
    TEST_ASSERT_TRUE(Action::SET == transfer.next(0));
}

static void test_transfer_get_failing_does_not_block_the_set() {
    ProfileTransfer transfer;
    transfer.want(profileOf(180));
    transfer.onPeriod(DevState::IDLE, 0, 0);
    uint32_t now = 0;
    for (int attempt = 0; attempt < 3; attempt++) {
        TEST_ASSERT_TRUE(Action::GET == transfer.next(now));
        transfer.onSent(Action::GET);
        transfer.onProfileResponse(Action::GET, false, false, Profile(), "UI_BUSY", now);
        now += RATE_LIMIT_RETRY_MS;
    }
    TEST_ASSERT_FALSE(transfer.isDeviceKnown());
    TEST_ASSERT_TRUE(Action::SET == transfer.next(now)); // the grinder compares first on its side as well
}

static void test_transfer_start_has_priority() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onStartRequested(1000);
    TEST_ASSERT_TRUE(transfer.isHeldByStart());
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(1000));
    transfer.onStartAccepted(1050, 3000);
    transfer.onPeriod(DevState::STARTING, 0, 1100);
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(1100));
    transfer.onPeriod(DevState::GRINDING, 0, 4100);
    transfer.onPeriod(DevState::DONE, 0, 9000);
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(9000));
    transfer.onPeriod(DevState::IDLE, 0, 12000); // result acknowledged
    TEST_ASSERT_FALSE(transfer.isHeldByStart());
    TEST_ASSERT_TRUE(Action::SET == transfer.next(12000));
}

static void test_transfer_refused_start_releases_the_hold() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onStartRequested(0);
    transfer.onStartFailed();
    TEST_ASSERT_TRUE(Action::SET == transfer.next(0));
}

static void test_transfer_start_that_never_shows_up_is_given_up() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onStartRequested(0);
    transfer.onStartAccepted(10, 3000);
    transfer.onPeriod(DevState::IDLE, 0, 3000);
    TEST_ASSERT_TRUE(transfer.isHeldByStart());
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(3000));
    transfer.onPeriod(DevState::IDLE, 0, 5011); // lead-in plus 2 s grace over
    TEST_ASSERT_FALSE(transfer.isHeldByStart());
    TEST_ASSERT_TRUE(Action::SET == transfer.next(5011));
}

static void test_transfer_cancelled_lead_in_releases_the_hold() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onStartRequested(0);
    transfer.onStartAccepted(10, 3000);
    transfer.onPeriod(DevState::STARTING, 0, 500);
    transfer.onPeriod(DevState::IDLE, 0, 1500); // cancelled by touch
    TEST_ASSERT_FALSE(transfer.isHeldByStart());
}

static void test_transfer_reset_forgets_the_link() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onStartRequested(0);
    transfer.reset();
    TEST_ASSERT_FALSE(transfer.hasWanted());
    TEST_ASSERT_FALSE(transfer.isHeldByStart());
    TEST_ASSERT_FALSE(transfer.isDeviceKnown());
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(0)); // waits for the first periodInfo of the new connection
}

static void test_transfer_ignores_a_wish_without_a_dose() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(-1, 100, 600));
    TEST_ASSERT_FALSE(transfer.hasWanted());
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(0));
}

static void test_transfer_clock_wrap() {
    ProfileTransfer transfer = readyTransfer(0xFFFFFF00u);
    transfer.want(profileOf(180));
    transfer.onSent(transfer.next(0xFFFFFF00u));
    transfer.onProfileResponse(Action::SET, false, false, Profile(), "RATE_LIMITED", 0xFFFFFF00u);
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(0xFFFFFF10u));
    TEST_ASSERT_TRUE(Action::SET == transfer.next(0xFFFFFF00u + RATE_LIMIT_RETRY_MS)); // wrapped past zero
}

static void test_transfer_works_after_weeks_of_uptime() {
    // millis() above 2^31 (about 25 days): an unarmed deadline must not block the first requests.
    ProfileTransfer transfer;
    transfer.want(profileOf(180));
    transfer.onPeriod(DevState::IDLE, 0, 0x90000000u);
    TEST_ASSERT_TRUE(Action::GET == transfer.next(0x90000000u));
    transfer.onSent(Action::GET);
    transfer.onProfileResponse(Action::GET, false, false, Profile(), "NOT_FOUND", 0x90000000u);
    TEST_ASSERT_TRUE(Action::SET == transfer.next(0x90000000u));
}

static void test_transfer_waits_after_a_stored_change_without_burning_an_attempt() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onSent(transfer.next(0));
    transfer.onProfileResponse(Action::SET, true, true, profileOf(180), "", 0, true);
    transfer.want(profileOf(190));
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(500));
    TEST_ASSERT_TRUE(Action::SET == transfer.next(RATE_LIMIT_RETRY_MS));
    // An unchanged answer wrote nothing, so nothing to wait for.
    ProfileTransfer unchanged = readyTransfer();
    unchanged.want(profileOf(180));
    unchanged.onSent(unchanged.next(0));
    unchanged.onProfileResponse(Action::SET, true, true, profileOf(180), "", 0, false);
    unchanged.want(profileOf(190));
    TEST_ASSERT_TRUE(Action::SET == unchanged.next(1));
}

static void test_deadline_does_not_flip_after_2_pow_31_ms() {
    Deadline deadline;
    TEST_ASSERT_TRUE(deadline.passed(123)); // not armed
    deadline.set(1000, 1100);
    TEST_ASSERT_FALSE(deadline.passed(1500));
    TEST_ASSERT_TRUE(deadline.passed(2100));
    TEST_ASSERT_TRUE(deadline.passed(1000u + 0x90000000u)); // far later: still passed
    TEST_ASSERT_TRUE(deadline.passed(1500));                // and never armed again by itself
}

static void test_profile_from_settings_rejects_non_finite_numbers() {
    Profile profile;
    std::string dropped;
    GrinderSettings settings;
    settings.dose = INFINITY;
    TEST_ASSERT_FALSE(profileFromSettings(settings, fullCaps(), profile, dropped));
    settings.dose = NAN;
    TEST_ASSERT_FALSE(profileFromSettings(settings, fullCaps(), profile, dropped));
    settings.dose = 18.0f;
    settings.grindSize = INFINITY;
    TEST_ASSERT_TRUE(profileFromSettings(settings, fullCaps(), profile, dropped));
    TEST_ASSERT_FALSE(profile.hasGrindSize());
}

// ---- step 8 tester additions: hostile baseInfo, hold release, retry timing -------------------------------------------------

static Message baseInfoWith(const char *fields) { return parse(std::string(R"({"broadcast":{"baseInfo":{)") + fields + "}}}"); }

static void test_hostile_base_info_wrong_types_are_not_usable_or_false() {
    // proto must be the number 1
    TEST_ASSERT_FALSE(baseInfoWith(R"("device":"jaapp-gbw","proto":"1","caps":{"grindByWeight":true})").caps.usable);
    TEST_ASSERT_FALSE(baseInfoWith(R"("device":"jaapp-gbw","proto":2,"caps":{"grindByWeight":true})").caps.usable);
    TEST_ASSERT_FALSE(baseInfoWith(R"("device":"jaapp-gbw","proto":1.5,"caps":{"grindByWeight":true})").caps.usable);
    TEST_ASSERT_FALSE(baseInfoWith(R"("device":"jaapp-gbw","proto":null)").caps.usable);
    TEST_ASSERT_FALSE(baseInfoWith(R"("device":"jaapp-gbw")").caps.usable);
    // device must match exactly
    TEST_ASSERT_FALSE(baseInfoWith(R"("device":"jaapp-gbw2","proto":1)").caps.usable);
    TEST_ASSERT_FALSE(baseInfoWith(R"("device":"JAAPP-GBW","proto":1)").caps.usable);
    TEST_ASSERT_FALSE(baseInfoWith(R"("device":5,"proto":1)").caps.usable);
    TEST_ASSERT_FALSE(baseInfoWith(R"("proto":1)").caps.usable);
    // flags must be real booleans
    const Message strings = baseInfoWith(R"("device":"jaapp-gbw","proto":1,"caps":{"grindByWeight":"true","profile":1,"grindSize":"yes","rpm":[true]})");
    TEST_ASSERT_TRUE(strings.caps.usable);
    TEST_ASSERT_FALSE(strings.caps.grindByWeight);
    TEST_ASSERT_FALSE(strings.caps.profile);
    TEST_ASSERT_FALSE(strings.caps.grindSize);
    TEST_ASSERT_FALSE(strings.caps.rpm);
    // caps missing or not an object: usable, every flag false, limits stay at the protocol values
    for (const char *fields : {R"("device":"jaapp-gbw","proto":1)", R"("device":"jaapp-gbw","proto":1,"caps":[true,true])",
                               R"("device":"jaapp-gbw","proto":1,"caps":"all")", R"("device":"jaapp-gbw","proto":1,"caps":null)"}) {
        const Message message = baseInfoWith(fields);
        TEST_ASSERT_TRUE_MESSAGE(message.caps.usable, fields);
        TEST_ASSERT_FALSE_MESSAGE(message.caps.grindByWeight || message.caps.profile || message.caps.grindSize || message.caps.rpm, fields);
        TEST_ASSERT_FLOAT_WITHIN(0.001f, DOSE_MAX_G, message.caps.doseMax);
    }
    // grindSize/rpm need the profile flag
    const Message noProfile = baseInfoWith(R"("device":"jaapp-gbw","proto":1,"caps":{"grindByWeight":true,"profile":false,"grindSize":true,"rpm":true})");
    TEST_ASSERT_TRUE(noProfile.caps.grindByWeight);
    TEST_ASSERT_FALSE(noProfile.caps.grindSize);
    TEST_ASSERT_FALSE(noProfile.caps.rpm);
}

static void test_hostile_base_info_limits_are_clamped_never_widened() {
    const Message wide = baseInfoWith(R"("device":"jaapp-gbw","proto":1,"caps":{"profile":true,"grindSize":true,"rpm":true,"doseMin":1.0,"doseMax":1e308,"grindSizeMax":5000,"rpmMax":99999})");
    TEST_ASSERT_FLOAT_WITHIN(0.001f, DOSE_MIN_G, wide.caps.doseMin);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, DOSE_MAX_G, wide.caps.doseMax);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, GRIND_SIZE_MAX, wide.caps.grindSizeMax);
    TEST_ASSERT_EQUAL(RPM_MAX, wide.caps.rpmMax);
    const Message negative = baseInfoWith(R"("device":"jaapp-gbw","proto":1,"caps":{"profile":true,"grindSize":true,"rpm":true,"grindSizeMax":-3,"rpmMax":-5})");
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, negative.caps.grindSizeMax);
    TEST_ASSERT_EQUAL(0, negative.caps.rpmMax);
    // a fractional rpmMax is ignored (protocol value stays), strings are ignored
    const Message odd = baseInfoWith(R"("device":"jaapp-gbw","proto":1,"caps":{"profile":true,"rpm":true,"rpmMax":5.5,"doseMax":"30","doseMin":"10"})");
    TEST_ASSERT_EQUAL(RPM_MAX, odd.caps.rpmMax);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, DOSE_MAX_G, odd.caps.doseMax);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, DOSE_MIN_G, odd.caps.doseMin);
    // a narrowed range is honoured
    const Message narrow = baseInfoWith(R"("device":"jaapp-gbw","proto":1,"caps":{"profile":true,"doseMin":10.0,"doseMax":40.0})");
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 10.0f, narrow.caps.doseMin);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 40.0f, narrow.caps.doseMax);
    // an inverted range switches every capability off
    const Message inverted = baseInfoWith(R"("device":"jaapp-gbw","proto":1,"caps":{"grindByWeight":true,"profile":true,"grindSize":true,"rpm":true,"doseMin":50.0,"doseMax":10.0})");
    TEST_ASSERT_TRUE(inverted.caps.usable);
    TEST_ASSERT_FALSE(inverted.caps.grindByWeight || inverted.caps.profile || inverted.caps.grindSize || inverted.caps.rpm);
}

static void test_hostile_base_info_non_object_and_truncated() {
    Message message;
    TEST_ASSERT_TRUE(parseMessage(R"({"broadcast":{"baseInfo":"jaapp-gbw"}})", message));
    TEST_ASSERT_FALSE(message.hasBaseInfo);
    Message arrayCase;
    TEST_ASSERT_TRUE(parseMessage(R"({"broadcast":{"baseInfo":[1,2]}})", arrayCase));
    TEST_ASSERT_FALSE(arrayCase.hasBaseInfo);
    Message truncated;
    TEST_ASSERT_FALSE(parseMessage(R"({"broadcast":{"baseInfo":{"device":"jaapp-gbw","proto":1,"caps":{"grindByWe)", truncated));
    TEST_ASSERT_FALSE(truncated.caps.usable);
    // hostile limits applied to a recipe: nothing outside the narrowed range is sent
    const Message narrow = baseInfoWith(R"("device":"jaapp-gbw","proto":1,"caps":{"profile":true,"doseMin":10.0,"doseMax":40.0})");
    GrinderSettings settings;
    settings.dose = 8.0f;
    Profile profile;
    std::string dropped;
    TEST_ASSERT_FALSE(profileFromSettings(settings, narrow.caps, profile, dropped));
    settings.dose = 40.0f;
    TEST_ASSERT_TRUE(profileFromSettings(settings, narrow.caps, profile, dropped));
    settings.dose = 40.1f;
    TEST_ASSERT_FALSE(profileFromSettings(settings, narrow.caps, profile, dropped));
}

static void test_hold_blocks_get_as_well_and_a_second_start_rearms_it() {
    ProfileTransfer transfer;
    transfer.want(profileOf(180));
    transfer.onPeriod(DevState::IDLE, 0, 0);
    transfer.onStartRequested(0); // before the first get
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(0)); // not even a get while a start is pending
    transfer.onStartFailed();
    TEST_ASSERT_TRUE(Action::GET == transfer.next(0));
}

static void test_hold_long_lead_in_grace_and_active_rearm() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onStartRequested(0);
    transfer.onStartAccepted(0, 10000);
    transfer.onPeriod(DevState::IDLE, 0, 11999);
    TEST_ASSERT_TRUE(transfer.isHeldByStart()); // 10 s lead-in + 2 s grace not over
    transfer.onPeriod(DevState::IDLE, 0, 12001);
    TEST_ASSERT_FALSE(transfer.isHeldByStart());
    // a zero lead-in in the answer falls back to the protocol lead-in
    ProfileTransfer other = readyTransfer();
    other.want(profileOf(180));
    other.onStartRequested(0);
    other.onStartAccepted(0, 0);
    other.onPeriod(DevState::IDLE, 0, 4999);
    TEST_ASSERT_TRUE(other.isHeldByStart());
    other.onPeriod(DevState::IDLE, 0, 5001);
    TEST_ASSERT_FALSE(other.isHeldByStart());
    // a second start request re-arms: the active state seen earlier does not count
    ProfileTransfer again = readyTransfer();
    again.onStartRequested(0);
    again.onPeriod(DevState::GRINDING, 0, 100);
    again.onPeriod(DevState::IDLE, 0, 200);
    TEST_ASSERT_FALSE(again.isHeldByStart());
    again.onStartRequested(300);
    TEST_ASSERT_TRUE(again.isHeldByStart());
    again.onPeriod(DevState::IDLE, 0, 400);
    TEST_ASSERT_TRUE(again.isHeldByStart());
}

static void test_hold_stays_through_starting_grinding_and_done() {
    ProfileTransfer transfer = readyTransfer();
    transfer.want(profileOf(180));
    transfer.onStartRequested(0);
    transfer.onStartAccepted(0, 3000);
    for (const DevState state : {DevState::STARTING, DevState::GRINDING, DevState::GRINDING, DevState::DONE}) {
        transfer.onPeriod(state, 0, 60000); // even far beyond the grace: a visible grind keeps the hold
        TEST_ASSERT_TRUE(transfer.isHeldByStart());
        TEST_ASSERT_TRUE(Action::NONE == transfer.next(60000));
    }
    transfer.onPeriod(DevState::IDLE, 0, 60100);
    TEST_ASSERT_FALSE(transfer.isHeldByStart());
    TEST_ASSERT_TRUE(Action::SET == transfer.next(60100));
}

static void test_hold_a_profile_rev_during_the_grind_rereads_after_release() {
    ProfileTransfer transfer = readyTransfer();
    transfer.onStartRequested(0);
    transfer.onStartAccepted(0, 3000);
    transfer.onPeriod(DevState::GRINDING, 5, 100); // profileRev moved while grinding
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(100));
    transfer.onPeriod(DevState::IDLE, 5, 200);
    TEST_ASSERT_TRUE(Action::GET == transfer.next(200)); // read again, nothing is pushed (no wish)
}

static void test_hostile_grinder_state_unknown_never_sets() {
    ProfileTransfer transfer;
    transfer.want(profileOf(180));
    transfer.onPeriod(DevState::UNKNOWN, 0, 0);
    TEST_ASSERT_TRUE(Action::GET == transfer.next(0));
    transfer.onSent(Action::GET);
    transfer.onProfileResponse(Action::GET, false, false, Profile(), "NOT_FOUND", 0);
    for (const DevState state : {DevState::UNKNOWN, DevState::STARTING, DevState::GRINDING, DevState::DONE, DevState::UPDATING}) {
        transfer.onPeriod(state, 0, 10);
        TEST_ASSERT_TRUE(Action::NONE == transfer.next(10));
    }
    transfer.onPeriod(DevState::WARNING, 0, 20);
    TEST_ASSERT_TRUE(Action::SET == transfer.next(20));
}

static void test_stored_change_delays_next_set_unchanged_does_not() {
    ProfileTransfer transfer = readyTransfer(1000);
    transfer.want(profileOf(180));
    transfer.onSent(transfer.next(1000));
    transfer.onProfileResponse(Action::SET, true, true, profileOf(180), "", 1000, true);
    transfer.want(profileOf(190));
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(1500));
    TEST_ASSERT_TRUE(Action::NONE == transfer.next(2099));
    TEST_ASSERT_TRUE(Action::SET == transfer.next(2100));
    // an unchanged answer costs no wait
    ProfileTransfer quiet = readyTransfer(1000);
    quiet.want(profileOf(180));
    quiet.onSent(quiet.next(1000));
    quiet.onProfileResponse(Action::SET, true, true, profileOf(180), "", 1000, false);
    quiet.want(profileOf(190));
    TEST_ASSERT_TRUE(Action::SET == quiet.next(1001));
}

static void test_get_updating_does_not_count_attempts() {
    ProfileTransfer transfer;
    transfer.want(profileOf(180));
    transfer.onPeriod(DevState::IDLE, 0, 0);
    for (int i = 0; i < 6; i++) {
        const uint32_t now = static_cast<uint32_t>(i) * RATE_LIMIT_RETRY_MS;
        TEST_ASSERT_TRUE(Action::GET == transfer.next(now));
        transfer.onSent(Action::GET);
        transfer.onProfileResponse(Action::GET, false, false, Profile(), "UPDATING", now);
    }
    TEST_ASSERT_TRUE(Action::GET == transfer.next(6 * RATE_LIMIT_RETRY_MS));
}

int main(int, char **) {
    UNITY_BEGIN();
    loadVectors();
    RUN_TEST(test_vector_frames_encode_to_golden_bytes);
    RUN_TEST(test_vector_single_packets);
    RUN_TEST(test_vector_reassembly);
    RUN_TEST(test_vector_constants_match);
    RUN_TEST(test_vector_base_info_capabilities);
    RUN_TEST(test_vector_period_info);
    RUN_TEST(test_vector_result_broadcasts);
    RUN_TEST(test_vector_responses_parse);
    RUN_TEST(test_vector_requests_match_builders);
    RUN_TEST(test_handshake_matches_motto);
    RUN_TEST(test_profile_set_request_shapes);
    RUN_TEST(test_profile_set_request_keeps_the_unit_safe);
    RUN_TEST(test_start_stop_and_result_requests);
    RUN_TEST(test_requests_fit_one_request);
    RUN_TEST(test_device_name_matching);
    RUN_TEST(test_capabilities_are_false_without_base_info);
    RUN_TEST(test_capabilities_for_another_device_or_flag_false);
    RUN_TEST(test_dev_state_mapping);
    RUN_TEST(test_dev_state_name_round_trips);
    RUN_TEST(test_parse_tolerates_unknown_and_invalid_input);
    RUN_TEST(test_profile_from_settings_dose_only);
    RUN_TEST(test_profile_from_settings_full);
    RUN_TEST(test_profile_from_settings_dose_outside_range_sends_nothing);
    RUN_TEST(test_profile_from_settings_without_dose);
    RUN_TEST(test_profile_from_settings_drops_fields_without_flag_or_outside_limit);
    RUN_TEST(test_profile_from_settings_needs_profile_capability);
    RUN_TEST(test_transfer_reads_the_grinder_before_writing);
    RUN_TEST(test_transfer_compare_first_sends_nothing_when_equal);
    RUN_TEST(test_transfer_differs_in_a_cleared_field);
    RUN_TEST(test_transfer_waits_for_an_accepting_state);
    RUN_TEST(test_transfer_rate_limited_retries_after_1100_ms_up_to_3_times);
    RUN_TEST(test_transfer_rate_limited_then_success);
    RUN_TEST(test_transfer_state_refusals_wait_for_a_state_change_without_counting);
    RUN_TEST(test_transfer_edit_screen_then_back_to_ready);
    RUN_TEST(test_transfer_busy_and_ui_busy_retry_shortly);
    RUN_TEST(test_transfer_other_failures_stop_after_three_attempts);
    RUN_TEST(test_transfer_timeout_counts_as_an_attempt);
    RUN_TEST(test_transfer_latest_wish_wins);
    RUN_TEST(test_transfer_profile_rev_rereads_but_never_repushes);
    RUN_TEST(test_transfer_profile_rev_change_while_get_in_flight_reads_again);
    RUN_TEST(test_transfer_get_not_found_then_set);
    RUN_TEST(test_transfer_get_failing_does_not_block_the_set);
    RUN_TEST(test_transfer_start_has_priority);
    RUN_TEST(test_transfer_refused_start_releases_the_hold);
    RUN_TEST(test_transfer_start_that_never_shows_up_is_given_up);
    RUN_TEST(test_transfer_cancelled_lead_in_releases_the_hold);
    RUN_TEST(test_transfer_reset_forgets_the_link);
    RUN_TEST(test_transfer_ignores_a_wish_without_a_dose);
    RUN_TEST(test_transfer_clock_wrap);
    RUN_TEST(test_transfer_works_after_weeks_of_uptime);
    RUN_TEST(test_transfer_waits_after_a_stored_change_without_burning_an_attempt);
    RUN_TEST(test_deadline_does_not_flip_after_2_pow_31_ms);
    RUN_TEST(test_profile_from_settings_rejects_non_finite_numbers);
    RUN_TEST(test_hostile_base_info_wrong_types_are_not_usable_or_false);
    RUN_TEST(test_hostile_base_info_limits_are_clamped_never_widened);
    RUN_TEST(test_hostile_base_info_non_object_and_truncated);
    RUN_TEST(test_hold_blocks_get_as_well_and_a_second_start_rearms_it);
    RUN_TEST(test_hold_long_lead_in_grace_and_active_rearm);
    RUN_TEST(test_hold_stays_through_starting_grinding_and_done);
    RUN_TEST(test_hold_a_profile_rev_during_the_grind_rereads_after_release);
    RUN_TEST(test_hostile_grinder_state_unknown_never_sets);
    RUN_TEST(test_stored_change_delays_next_set_unchanged_does_not);
    RUN_TEST(test_get_updating_does_not_count_attempts);
    return UNITY_END();
}
