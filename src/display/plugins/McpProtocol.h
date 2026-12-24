#pragma once
#include <ArduinoJson.h>
#include <array>
#include <cstring>
#include <string>
#include <string_view>

namespace mcp {
inline std::string_view trim(std::string_view value) {
    auto first = value.find_first_not_of(" \t");
    if (first == std::string_view::npos)
        return {};
    return value.substr(first, value.find_last_not_of(" \t") - first + 1);
}
inline bool equalAscii(std::string_view value, std::string_view lower) {
    if (value.size() != lower.size())
        return false;
    for (size_t i = 0; i < value.size(); i++) {
        char c = value[i];
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
        if (c != lower[i])
            return false;
    }
    return true;
}
// RFC 9110 section 12.4.2: a zero quality value means not acceptable.
inline bool positiveQuality(std::string_view q) {
    if (q.empty() || q.size() > 5 || (q.size() > 1 && q[1] != '.') || (q[0] != '0' && q[0] != '1'))
        return false;
    bool positive = q[0] == '1';
    for (size_t i = 2; i < q.size(); i++) {
        if (q[i] < '0' || q[i] > '9' || (q[0] == '1' && q[i] != '0'))
            return false;
        positive |= q[i] != '0';
    }
    return positive;
}
// Consume a single HTTP list element, keeping separators inside quoted parameters.
inline bool takePart(std::string_view &value, char delimiter, std::string_view &part) {
    bool quoted = false;
    bool escaped = false;
    size_t i = 0;
    for (char c : value) {
        if (escaped)
            escaped = false;
        else if (quoted && c == '\\')
            escaped = true;
        else if (c == '"')
            quoted = !quoted;
        else if (!quoted && c == delimiter)
            break;
        ++i;
    }
    part = trim(value.substr(0, i));
    value.remove_prefix(i < value.size() ? i + 1 : i);
    return !quoted;
}
inline bool acceptableParameters(std::string_view parameters) {
    while (!parameters.empty()) {
        std::string_view part;
        if (!takePart(parameters, ';', part))
            return false;
        auto eq = part.find('=');
        if (equalAscii(trim(part.substr(0, eq)), "q") &&
            (eq == std::string_view::npos || !positiveQuality(trim(part.substr(eq + 1)))))
            return false;
    }
    return true;
}
inline bool acceptsMcp(std::string_view value) {
    bool json = false;
    bool events = false;
    while (!value.empty()) {
        std::string_view range;
        std::string_view type;
        if (!takePart(value, ',', range) || !takePart(range, ';', type))
            return false;
        if (!acceptableParameters(range))
            continue;
        json |= equalAscii(type, "application/json");
        events |= equalAscii(type, "text/event-stream");
    }
    return json && events;
}
// ArduinoJson stops after the first object. Retain the reader position to reject
// concatenated messages and non-whitespace suffixes in a single HTTP POST.
struct BodyReader {
    std::string_view remaining;
    int read() {
        if (remaining.empty())
            return -1;
        unsigned char byte = remaining.front();
        remaining.remove_prefix(1);
        return byte;
    }
};
inline bool parseBody(JsonDocument &in, std::string_view body) {
    BodyReader reader{body};
    return !deserializeJson(in, reader, DeserializationOption::NestingLimit(8)) &&
           reader.remaining.find_first_not_of(" \r\n\t") == std::string_view::npos;
}
enum class Group { Basic, Profile, History };
struct Tool {
    const char *name;
    const char *description;
    std::array<const char *, 4> parameters;
    Group group = Group::Basic;
    bool required = false;
    bool write = false;
};
constexpr std::array<Tool, 17> tools = {{
    {"get_machine_status",
     "Hardware, firmware, capabilities, add-ons, mode, busy state, active profile, temperature, pressure and water level",
     {}},
    {"get_settings", "Read temperature, pressure, volumetric and scale settings without credentials", {}},
    {"get_diagnostics", "Active warnings and errors, display uptime, heap, reset reason, Wi-Fi and controller link health", {}},
    {"get_maintenance_status", "Backflush and descaling schedule baselines, intervals, shot counts and due flags", {}},
    {"get_scale_status", "Selected scale source, physical weight, Bluetooth connection and battery, hardware cells", {}},
    {"list_profiles", "Saved profile summaries, ten per page. Continue with nextOffset.", {"offset"}},
    {"get_profile", "Saved profile by ID (defaults to active)", {"id"}},
    {"validate_profile",
     "Validate a full brew profile against device capabilities. Use get_profile as template.",
     {"profile"},
     Group::Profile,
     true},
    {"list_shots",
     "Newest first, including settling time. Optional recipe fields via includeNotes. Continue with nextOffset.",
     {"limit", "offset", "includeNotes"},
     Group::History},
    {"get_shot",
     "Active metrics and phases by decimal ID (default latest, v7/v8). Optional notes and 40-point preview. For all samples use "
     "rawOffset=0 then nextRawOffset, without notes or preview.",
     {"id", "includeCurve", "includeNotes", "rawOffset"},
     Group::History},
    {"create_profile",
     "Save a new profile immediately. Omit id, selected and favorite. Unsaved adjustments may reset.",
     {"profile"},
     Group::Profile,
     true,
     true},
    {"update_profile",
     "Immediately replace a saved profile in full by id. Unsaved adjustments may reset.",
     {"id", "profile"},
     Group::Profile,
     true,
     true},
    {"select_profile",
     "Immediately select a saved profile without brewing. Unsaved adjustments may reset.",
     {"id"},
     Group::Profile,
     true,
     true},
    {"set_profile_favorite", "Set the favorite flag on a user profile", {"id", "favorite"}, Group::Profile, true, true},
    {"delete_profile",
     "Permanently delete an inactive, non-startup user profile and image. Repeat its ID in confirmId.",
     {"id", "confirmId"},
     Group::Profile,
     true,
     true},
    {"delete_shot",
     "Permanently delete one shot log and notes. Repeat the decimal ID in confirmId. No latest.",
     {"id", "confirmId"},
     Group::History,
     true,
     true},
    {"update_shot_notes",
     "Immediately save edits by decimal shot id (newest 20): notes, beanType, grindSetting, doseIn/doseOut (strings), rating "
     "(0-5), "
     "balanceTaste.",
     {"id", "patch"},
     Group::History,
     true,
     true},
}};
inline const Tool *findTool(std::string_view name) {
    for (const auto &tool : tools)
        if (name == tool.name)
            return &tool;
    return nullptr;
}
inline bool objectParam(std::string_view key) { return key == "profile" || key == "patch"; }
inline void describeField(JsonObject field, std::string_view key) {
    if (key == "includeCurve" || key == "includeNotes" || key == "favorite") {
        field["type"] = "boolean";
    } else if (objectParam(key)) {
        field["type"] = "object";
        field["minProperties"] = 1;
    } else if (key == "offset" || key == "rawOffset" || key == "limit") {
        field["type"] = "integer";
        field["minimum"] = key == "limit" ? 1 : 0;
        if (key == "limit")
            field["maximum"] = 20;
    } else {
        field["type"] = "string";
        field["minLength"] = 1;
        field["maxLength"] = 64;
    }
}
inline void describe(JsonArray list, bool writes) {
    for (const auto &tool : tools) {
        if (tool.write && !writes)
            continue;
        auto item = list.add<JsonObject>();
        item["name"] = tool.name;
        item["description"] = tool.description;
        item["annotations"]["readOnlyHint"] = !tool.write;
        if (tool.write)
            item["annotations"]["destructiveHint"] = !strncmp(tool.name, "delete_", 7) || !strcmp(tool.name, "update_profile");
        auto schema = item["inputSchema"].to<JsonObject>();
        schema["type"] = "object";
        schema["additionalProperties"] = false;
        auto props = schema["properties"].to<JsonObject>();
        for (auto key : tool.parameters) {
            if (!key)
                break;
            if (tool.required)
                schema["required"].add(key);
            describeField(props[key].to<JsonObject>(), key);
        }
    }
}
inline bool validField(std::string_view key, JsonVariantConst value) {
    if (key == "includeCurve" || key == "includeNotes" || key == "favorite")
        return value.is<bool>();
    if (objectParam(key))
        return value.as<JsonObjectConst>().size() > 0;
    if (key == "offset" || key == "rawOffset")
        return value.is<unsigned>();
    if (key == "limit")
        return value.is<unsigned>() && value.as<unsigned>() >= 1 && value.as<unsigned>() <= 20;
    auto id = value.as<JsonString>();
    return id.size() && id.size() <= 64U && !memchr(id.c_str(), 0, id.size());
}
inline bool valid(const Tool &tool, JsonObjectConst args) {
    size_t matched = 0;
    for (auto key : tool.parameters) {
        if (!key)
            break;
        if (!tool.required && args[key].isUnbound())
            continue;
        if (!validField(key, args[key]))
            return false;
        ++matched;
    }
    return matched == args.size() && (args["confirmId"].isUnbound() || args["confirmId"] == args["id"]);
}
inline int error(JsonDocument &out, int code, const char *message) {
    out.remove("result");
    out["error"]["code"] = code;
    out["error"]["message"] = message;
    return code == -32600 || code == -32700 ? 400 : 200;
}
// Older clients use handshake-based revisions. Never infer the
// protocol from a previous connection: a single endpoint serves both eras.
constexpr std::array<const char *, 4> versions = {"2026-07-28", "2025-11-25", "2025-06-18", "2025-03-26"};
struct Headers {
    const char *version = "";
    const char *method = "";
    const char *name = "";
};
inline bool legacy(const char *v) {
    for (size_t i = 1; i < versions.size(); ++i)
        if (!strcmp(v, versions[i]))
            return true;
    return false;
}
inline void supported(JsonArray list) {
    for (auto version : versions)
        list.add(version);
}
inline void identify(JsonObject info) {
    info["name"] = "gaggimate-display";
    info["version"] = "0.7.0";
}
inline int validateHeaders(JsonObjectConst request, const Headers &headers, JsonDocument &out) {
    auto params = request["params"];
    auto meta = params["_meta"];
    auto version = meta["io.modelcontextprotocol/protocolVersion"];
    auto method = request["method"];
    if (!version.is<const char *>() || !meta["io.modelcontextprotocol/clientCapabilities"].is<JsonObjectConst>()) {
        error(out, -32602, "Missing or invalid MCP request metadata");
        return 400;
    }
    auto name = method == "resources/read" ? params["uri"] : params["name"];
    bool named = method == "tools/call" || method == "prompts/get" || method == "resources/read";
    if (!*headers.version || !*headers.method || version != headers.version || method != headers.method ||
        (named && (!*headers.name || name != headers.name)) || (!named && *headers.name)) {
        error(out, -32020, "MCP header mismatch");
        return 400;
    }
    if (version != versions[0]) {
        error(out, -32022, "Unsupported protocol version");
        out["error"]["data"]["requested"] = version;
        supported(out["error"]["data"]["supported"].to<JsonArray>());
        return 400;
    }
    return 200;
}
inline int validateEnvelope(JsonObjectConst request, JsonDocument &out) {
    out["jsonrpc"] = "2.0";
    auto id = request["id"];
    bool notification = !id.is<JsonVariantConst>();
    if (!notification && (id.is<long long>() || id.is<const char *>()))
        out["id"] = id;
    if (request["jsonrpc"] != "2.0" || !request["method"].is<const char *>() || (!notification && out["id"].isNull()) ||
        request["result"].is<JsonVariantConst>() || request["error"].is<JsonVariantConst>())
        return error(out, -32600, "Invalid Request");
    if (notification)
        return 202;
    return 200;
}
inline bool usesMetadata(JsonObjectConst request, const Headers &headers) {
    auto params = request["params"];
    auto method = request["method"];
    return params["_meta"]["io.modelcontextprotocol/protocolVersion"].is<JsonVariantConst>() || method == "server/discover" ||
           (*headers.version && !legacy(headers.version)) || *headers.method || *headers.name;
}
inline JsonObject prepareResult(JsonDocument &out, JsonVariantConst method, bool modern) {
    auto result = out["result"].to<JsonObject>();
    if (modern) {
        result["resultType"] = "complete";
        if (method == "server/discover" || method == "tools/list") {
            result["ttlMs"] = 0;
            result["cacheScope"] = "private";
        }
        identify(result["_meta"]["io.modelcontextprotocol/serverInfo"].to<JsonObject>());
    }
    return result;
}
template <class Call> int callTool(JsonVariantConst params, JsonDocument &out, Call &call, bool writes) {
    auto result = out["result"].as<JsonObject>();
    auto args = params["arguments"].as<JsonObjectConst>();
    auto name = params["name"].as<JsonString>();
    const Tool *selected = name ? findTool({name.c_str(), name.size()}) : nullptr;
    if (!selected || (selected->write && !writes) || (params["arguments"].is<JsonVariantConst>() && args.isNull()))
        return error(out, -32602, "Unknown tool or invalid arguments");
    auto data = result["structuredContent"].to<JsonObject>();
    auto text = result["content"].to<JsonArray>().add<JsonObject>();
    text["type"] = "text";
    if (const char *failure =
            valid(*selected, args) ? call(*selected, args, data) : "Invalid arguments: check the tool input schema") {
        result.remove("structuredContent");
        result["isError"] = true;
        text["text"] = failure;
    } else {
        if (measureJson(data) > 8192)
            return error(out, -32603, "Result too large");
        std::string json;
        serializeJson(data, json);
        text["text"] = json;
    }
    return 200;
}
template <class Call>
int dispatch(JsonObjectConst request, JsonDocument &out, Call call, Headers headers = {}, bool writes = false) {
    int status = validateEnvelope(request, out);
    if (status != 200)
        return status;
    auto method = request["method"];
    auto params = request["params"];
    const bool modern = usesMetadata(request, headers);
    if (modern && validateHeaders(request, headers, out) != 200)
        return 400;
    if (params.is<JsonVariantConst>() && !params.is<JsonObjectConst>())
        return error(out, -32602, "Expected object params");
    auto result = prepareResult(out, method, modern);
    if (modern && method == "server/discover") {
        supported(result["supportedVersions"].to<JsonArray>());
        result["capabilities"]["tools"].to<JsonObject>();
    } else if (!modern && method == "initialize") {
        if (!params["protocolVersion"].is<const char *>() || !params["capabilities"].is<JsonObjectConst>() ||
            !params["clientInfo"]["name"].is<const char *>() || !params["clientInfo"]["version"].is<const char *>())
            return error(out, -32602, "Invalid initialize parameters");
        const char *requested = params["protocolVersion"];
        result["protocolVersion"] = legacy(requested) ? requested : versions[1];
        result["capabilities"]["tools"].to<JsonObject>();
        identify(result["serverInfo"].to<JsonObject>());
    } else if (method == "tools/list") {
        if (params["cursor"].is<JsonVariantConst>())
            return error(out, -32602, "Invalid cursor");
        describe(result["tools"].to<JsonArray>(), writes);
    } else if (method == "tools/call") {
        return callTool(params, out, call, writes);
    } else if (modern || method != "ping") {
        error(out, -32601, "Method not found");
        return modern ? 404 : 200;
    }
    return 200;
}
} // namespace mcp
