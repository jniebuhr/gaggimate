#include "../../src/display/plugins/McpProfileValidation.h"
#include <cassert>
#include <fstream>
#include <limits>

using namespace mcp::profile_detail;

int main() {
    constexpr Capabilities pro{true, true, true};
    constexpr Capabilities basic{false, false, false};
    JsonDocument doc;
    for (auto path : {"data/p/adapt.json", "data/p/auto.json", "data/p/lever.json", "data/p/lmleva.json", "data/p/9bar.json"}) {
        std::ifstream input(path);
        assert(!deserializeJson(doc, input));
        assert(!validate(doc.as<JsonObjectConst>(), pro));
        assert(validate(doc.as<JsonObjectConst>(), basic));
    }
    for (auto id : {"", "../x", "flush", "DeScAlE", "FLUSH", "a/b", "file.json"})
        assert(!userId(id));
    assert(!userId({"ok\0bad", 6}));
    assert(userId("B-23_a"));
    assert(isValidProfileId("flush") && !userId("flush"));
    assert(isValidProfileId(std::string(64, 'x')) && !isValidProfileId(std::string(65, 'x')));
    assert(!isValidProfileId({"ok\0bad", 6}));
    auto invalid = [&]() { return validate(doc.as<JsonObjectConst>(), pro) != nullptr; };
    constexpr Capabilities offlineScale{true, true, false};
    const auto recipe = doc.as<JsonObjectConst>();
    assert(!validate(recipe, validationCaps(offlineScale, true)));
    assert(validate(recipe, validationCaps(offlineScale, false)));
    assert(validate(recipe, validationCaps(basic, true)));
    auto phase = doc["phases"][0].as<JsonObject>();
    auto target = phase["targets"][0].as<JsonObject>();
    target["type"] = "ratio";
    assert(invalid());
    doc["dose"] = 18;
    assert(invalid());
    target["value"] = 2;
    assert(!invalid());
    target["operator"] = "gt";
    assert(invalid());
    target.remove("operator");
    phase["transition"]["target"] = "volumetric";
    phase["transition"]["type"] = "ease-out";
    phase["pump"]["pressure"] = -1;
    assert(!invalid());
    phase["transition"]["target"] = "pumped";
    assert(invalid()); // A ratio target supplies weight, not pumped volume.
    phase["transition"]["duration"] = 1;
    assert(!invalid());
    phase["transition"]["duration"] = 0;
    target["type"] = "pumped";
    assert(!invalid());
    target["type"] = "ratio";
    phase["transition"]["target"] = "volumetric";
    phase["pump"]["pressure"] = -0.5;
    assert(invalid());
    phase["pump"]["pressure"] = 13;
    assert(invalid());
    phase["pump"]["pressure"] = 9;
    phase["pump"]["ignored"] = 0;
    assert(invalid());
    phase["pump"].remove("ignored");
    phase["targets"][0]["type"] = "unknown";
    assert(invalid());
    phase.remove("targets");
    phase.remove("transition");
    phase["pump"] = 100;
    assert(!validate(doc.as<JsonObjectConst>(), basic));
    phase["pump"] = 40;
    assert(validate(doc.as<JsonObjectConst>(), basic));
    phase["duration"] = "10";
    assert(invalid());
    phase["duration"] = std::numeric_limits<double>::quiet_NaN();
    assert(invalid());
    phase["duration"] = 151;
    assert(!invalid());
    JsonDocument second;
    assert(second.set(phase));
    assert(doc["phases"].as<JsonArray>().add(second));
    assert(invalid());
    doc["phases"].remove(1);
    doc["temperature"] = 130;
    assert(invalid());
    doc["temperature"] = 93;
    doc["label"] = JsonString("ok\0hidden", 9);
    assert(invalid());
    for (auto malformed : {"\xed\xa0\x80", "\xe0\x9f\xbf", "\xf0\x8f\xbf\xbf", "\xf4\x90\x80\x80", "\xf0\x90\x80", "\xe2\x82!"}) {
        doc["label"] = malformed;
        assert(invalid());
    }
    doc["label"] = "\xe0\xa0\x80\xf4\x8f\xbf\xbf!";
    assert(!invalid());
    doc["label"] = "Café";
    assert(!invalid());
    phase["valve"] = 0;
    assert(invalid());
    phase["pump"] = 0;
    assert(!invalid());
    phase["targets"][0]["type"] = "volumetric";
    phase["targets"][0]["value"] = 36;
    assert(!invalid());
    assert(validate(doc.as<JsonObjectConst>(), basic));
    phase["targets"][0]["value"] = true;
    assert(invalid());
    doc["phases"].clear();
    assert(invalid());
}
