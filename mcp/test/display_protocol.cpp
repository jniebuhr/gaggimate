#include "../../src/display/plugins/McpAccess.h"
#include "../../src/display/plugins/McpProtocol.h"
#include <cassert>
#include <iostream>
static void checkOrigins() {
    constexpr auto host = "gaggimate.local";
    assert(mcp::allowedOrigin(false, "", host));
    const auto origin = [](const std::string &scheme, const char *authority) { return scheme + "://" + authority; };
    assert(mcp::allowedOrigin(true, origin("http", host), host));
    assert(mcp::allowedOrigin(true, origin("http", "192.168.1.5:80"), "192.168.1.5:80"));
    for (auto invalid : {"", "null", host, "http:gaggimate.local"})
        assert(!mcp::allowedOrigin(true, invalid, host));
    for (auto authority :
         {"other.local", "gaggimate.local.invalid", "gaggimate.local/", "user@gaggimate.local", "gaggimate.local:81"})
        assert(!mcp::allowedOrigin(true, origin("http", authority), host));
    assert(!mcp::allowedOrigin(true, origin("https", host), host));
    assert(mcp::checkAction("", true) != 200 && mcp::checkAction("", false) != 200);
}
static void checkAccess() {
    const std::string key(64, 'a');
    assert(mcp::matchesKey(key, key));
    assert(!mcp::matchesKey(key, std::string(64, 'b')));
    assert(!mcp::matchesKey(key, ""));
    bool writes = true;
    assert(mcp::readAccess(key, writes) && !writes);
    for (const auto &prefix : {key, key + std::string(64, 'b')}) {
        assert(mcp::readAccess(prefix + "1", writes) && !writes);
        assert(mcp::readAccess(prefix + "0", writes) && !writes);
        assert(!mcp::readAccess(prefix + "x", writes) && !writes);
    }
    assert(mcp::readAccess(key + "2", writes) && writes);
    assert(!mcp::readAccess(key + key + "2", writes) && !writes);
    assert(!mcp::readAccess(key + key, writes));
    assert(!mcp::readAccess("", writes));
    assert(mcp::checkAction("enable", false) == 200);
    assert(mcp::checkAction("enable", true) == 400);
    for (auto action : {"unlock", "lock", "rotate", "disable", "reveal"}) {
        assert(mcp::checkAction(action, false) == 409);
        assert(mcp::checkAction(action, true) == 200);
    }
    assert(mcp::checkAction("approve", true) == 400);
}
static void setPaginationArgument(JsonObject obj, std::string_view key) {
    if (key == "id")
        obj[key] = "latest";
    else if (key == "limit" || key == "offset" || key == "rawOffset")
        obj[key] = 1;
    else
        obj[key] = false;
}

static void checkParameterCombinations(const mcp::Tool &tool) {
    JsonDocument args;
    for (unsigned mask = 0; mask < (1U << tool.parameters.size()); ++mask) {
        auto obj = args.to<JsonObject>();
        for (unsigned i = 0; i < tool.parameters.size(); ++i) {
            if (!tool.parameters[i] || !(mask & (1U << i)))
                continue;
            setPaginationArgument(obj, tool.parameters[i]);
        }
        assert(mcp::valid(tool, obj));
    }
}

static void checkPaginationSchemas() {
    JsonDocument doc;
    auto list = doc.to<JsonArray>();
    mcp::describe(list, false);
    JsonObjectConst offset;
    JsonObjectConst limit;
    for (JsonObjectConst tool : list) {
        auto props = tool["inputSchema"]["properties"];
        if (tool["name"] == "list_profiles")
            offset = props["offset"].as<JsonObjectConst>();
        if (tool["name"] == "list_shots") {
            limit = props["limit"].as<JsonObjectConst>();
            assert(props["offset"]["minimum"] == 0 && props["includeNotes"]["type"] == "boolean");
        }
        if (tool["name"] == "get_shot")
            assert(props["includeCurve"]["type"] == "boolean" && props["includeNotes"]["type"] == "boolean");
    }
    for (auto name : {"get_shot", "list_shots"})
        checkParameterCombinations(*mcp::findTool(name));
    assert(offset["type"] == "integer");
    assert(offset["minimum"] == 0);
    assert(!offset["maximum"].is<JsonVariantConst>());
    assert(limit["type"] == "integer");
    assert(limit["minimum"] == 1);
    assert(limit["maximum"] == 20);
}
int main() {
    checkAccess();
    checkOrigins();
    checkPaginationSchemas();
    assert(mcp::acceptsMcp("Application/JSON, TEXT/event-stream;q=0.1"));
    assert(mcp::acceptsMcp("text/event-stream, application/json; q=1.000"));
    assert(!mcp::acceptsMcp("application/json;q=0, text/event-stream"));
    assert(!mcp::acceptsMcp("text/event-stream;Q=0.000,application/json"));
    assert(!mcp::acceptsMcp("application/jsonp, text/event-stream"));
    assert(!mcp::acceptsMcp(R"(text/plain;note="x,application/json,",text/event-stream)"));
    assert(!mcp::acceptsMcp("*/*"));
    assert(mcp::acceptsMcp(R"(application/json;note="a,b;c";q=0.5,text/event-stream)"));
    assert(!mcp::acceptsMcp(R"(application/json,text/event-stream;note="unfinished)"));
    assert(!mcp::acceptsMcp("text/event-stream, application/json; q=1.1"));
    JsonDocument message;
    assert(mcp::parseBody(message, R"({"nested":{"text":"}"}})"
                                   "\r\n"));
    assert(!mcp::parseBody(message, "{} {}"));
    assert(!mcp::parseBody(message, "{}x"));
    assert(!mcp::parseBody(message, "{"));
    std::string line;
    while (std::getline(std::cin, line)) {
        JsonDocument in;
        JsonDocument out;
        assert(!deserializeJson(in, line));
        int status = mcp::dispatch(
            in["body"].as<JsonObjectConst>(), out,
            [](const mcp::Tool &tool, JsonObjectConst, JsonObject data) -> const char * {
                data["called"] = tool.name;
                return nullptr;
            },
            {in["version"] | "", in["method"] | "", in["name"] | ""}, in["writes"] | false);
        std::string json;
        serializeJson(out, json);
        std::cout << status << " " << json << std::endl;
    }
}
