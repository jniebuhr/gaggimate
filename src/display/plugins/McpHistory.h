#pragma once
#include "McpShot.h"
#include "McpText.h"
#include <ArduinoJson.h>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <string>

namespace mcp::history_detail {
constexpr size_t window = 20;

inline double grams(JsonVariantConst value) {
    if (!validText(value, 8))
        return 0;
    const char *s = value.as<const char *>();
    size_t i = strspn(s, "0123456789");
    if (!i)
        return 0;
    if (s[i] == '.' && s[i + 1]) {
        ++i;
        i += strspn(s + i, "0123456789");
    }
    if (s[i])
        return 0;
    double n = atof(s);
    return n >= 0.1 && n <= 1000 ? n : 0;
}

inline bool validPatchField(JsonString key, JsonVariantConst v) {
    if (key == "rating")
        return v.is<unsigned>() && v.as<unsigned>() <= 5;
    if (key == "balanceTaste")
        return validText(v, 8) && (v == "balanced" || v == "sour" || v == "bitter");
    if (key == "doseIn" || key == "doseOut")
        return grams(v) != 0;
    if (key == "notes")
        return validText(v, 200, true);
    if (key == "beanType" || key == "grindSetting")
        return validText(v, 96);
    return false;
}

inline bool validPatch(JsonObjectConst patch) {
    // ArduinoJson iterators lack the iterator traits required by std::all_of.
    for (auto item : patch) {
        auto key = item.key();
        if (!key || std::memchr(key.c_str(), '\0', key.size()))
            return false;
        if (!validPatchField(key, item.value()))
            return false;
    }
    return patch.size() != 0;
}

inline std::string shotId(const ShotIndexEntry &entry) {
    std::array<char, 11> id;
    snprintf(id.data(), id.size(), "%lu", static_cast<unsigned long>(entry.id));
    return id.data();
}

template <class Store, class Busy>
const char *update(Store &store, const ShotIndexEntry &entry, JsonObjectConst patch, JsonObject data, Busy busy) {
    if (!validPatch(patch))
        return "Invalid shot notes patch";
    JsonDocument notes;
    if (!store.readNotesSnapshot(entry.id, notes) || notes.overflowed() ||
        (notes.isNull() && (entry.flags & SHOT_FLAG_HAS_NOTES)))
        return "Cannot read shot notes";
    for (auto item : patch)
        notes[item.key().c_str()] = item.value();
    if (entry.rating && notes["rating"].isNull())
        notes["rating"] = entry.rating;
    if (!patch["doseIn"].isNull() || !patch["doseOut"].isNull()) {
        const double in = grams(notes["doseIn"]);
        const double out = grams(notes["doseOut"]);
        std::array<char, 20> ratio{};
        if (in && out)
            snprintf(ratio.data(), ratio.size(), "%.2f", out / in);
        notes["ratio"] = ratio.data();
    }
    if (notes.overflowed())
        return "Out of memory";
    if (measureJson(notes) > 4096)
        return "Shot notes too large";
    if (busy() || store.isDeleteAllInProgress())
        return "Machine or history busy";
    if (!store.saveIndexedNotes(entry.id, notes))
        return "Failed to save shot notes or index";
    data["id"] = shotId(entry);
    data["saved"] = true;
    return nullptr;
}

inline void writeSummary(JsonObject row, const ShotIndexEntry &s) {
    row["id"] = shotId(s);
    row["timestamp"] = uint32_t(s.timestamp);
    row["profileId"] = std::string(s.profileId, strnlen(s.profileId, sizeof s.profileId));
    if (s.avgFlow)
        row["avgFlowMlS"] = s.avgFlow / 100.0;
    row["profile"] = std::string(s.profileName, strnlen(s.profileName, sizeof s.profileName));
    row["durationMs"] = uint32_t(s.duration);
    if (s.volume)
        row["weightG"] = s.volume / 10.0;
    if (s.rating)
        row["rating"] = s.rating;
    if (s.avgTemp)
        row["avgTempC"] = s.avgTemp / 10.0;
    if (s.maxPressure)
        row["maxPressureBar"] = s.maxPressure / 10.0;
}

inline void describe(JsonObject row, const ShotIndexEntry &s, JsonObjectConst notes) {
    writeSummary(row, s);
    for (auto key : {"beanType", "doseIn", "doseOut", "ratio", "grindSetting", "balanceTaste"})
        if (validText(notes[key], 96))
            row[key] = notes[key];
}

template <class Store> bool readNotes(Store &store, uint32_t id, JsonDocument &notes) {
    std::lock_guard<std::mutex> lock(store.getNotesLock());
    return store.readNotesSnapshot(id, notes) && !notes.overflowed();
}

template <class Store> const char *listShots(Store &store, JsonObjectConst args, JsonObject data) {
    const unsigned limit = args["limit"] | 10U;
    const unsigned offset = args["offset"] | 0U;
    if (!limit || limit > window)
        return "Invalid shot limit";
    using Entries = std::array<ShotIndexEntry, window + 1>;
    std::unique_ptr<Entries> entries(new (std::nothrow) Entries);
    if (!entries)
        return "Out of memory";
    const size_t count = store.readRecentEntries(entries->data(), limit + 1, offset);
    auto rows = data["shots"].to<JsonArray>();
    // Reserve room for the continuation offset, even with long UTF-8 recipe fields.
    size_t bytes = 48;
    for (size_t i = 0; i < count && i < limit; ++i) {
        JsonDocument notes;
        if (args["includeNotes"] == true && !readNotes(store, (*entries)[i].id, notes))
            return "Cannot read shot notes";
        auto row = rows.add<JsonObject>();
        describe(row, (*entries)[i], notes.as<JsonObjectConst>());
        bytes += measureJson(row) + 1;
        if (bytes > 8192) {
            rows.remove(i);
            break;
        }
    }
    if (rows.size() < count)
        data["nextOffset"] = offset + rows.size();
    return nullptr;
}

template <class Store> const char *lookup(Store &store, JsonObjectConst args, ShotIndexEntry &entry, bool deleting) {
    const char *id = args["id"] | "latest";
    std::optional<uint32_t> target;
    if (deleting || strcmp(id, "latest")) {
        if (!validText(args["id"], 10) || !*id || id[strspn(id, "0123456789")] || (*id == '0' && id[1]))
            return "Invalid shot ID";
        auto number = strtoull(id, nullptr, 10);
        if (number > UINT32_MAX)
            return "Invalid shot ID";
        target = uint32_t(number);
    }
    return store.readRecentEntries(&entry, 1, 0, target) ? nullptr : "Shot not found";
}

template <class Store> const char *getShot(Store &store, JsonObjectConst args, JsonObject data) {
    ShotIndexEntry entry{};
    if (auto error = lookup(store, args, entry, false))
        return error;
    if (!args["rawOffset"].isUnbound()) {
        if (args["includeNotes"] == true || args["includeCurve"] == true)
            return "Request raw samples separately from notes and curve preview";
        auto file = store.openShotLog(entry.id);
        data["id"] = shotId(entry);
        return file ? rawPage(file, args["rawOffset"].as<unsigned>(), data) : "Shot log unavailable";
    }
    writeSummary(data, entry);
    if (args["includeNotes"] == true) {
        JsonDocument notes;
        if (!readNotes(store, entry.id, notes))
            return "Cannot read shot notes";
        data["notes"] = notes;
    }
    auto file = store.openShotLog(entry.id);
    if (!file)
        return "Shot log unavailable";
    if (auto error = analyze(file, args["includeCurve"] == true, data))
        return error;
    if (measureJson(data) > 8192)
        return "Result too large; request notes and curve separately";
    return nullptr;
}

template <class Store, class Busy> const char *deleteShot(Store &store, JsonObjectConst args, JsonObject data, Busy busy) {
    ShotIndexEntry entry{};
    if (auto error = lookup(store, args, entry, true))
        return error;
    if (args["confirmId"] != shotId(entry) || busy() || store.isDeleteAllInProgress())
        return "Machine busy or confirmation mismatch";
    if (!store.deleteShot(entry.id))
        return "Could not fully delete shot; check device state";
    data["id"] = shotId(entry);
    data["deleted"] = true;
    return nullptr;
}

template <class Store, class Busy>
const char *run(Store &store, const char *name, JsonObjectConst args, JsonObject data, Busy busy) {
    if (store.isDeleteAllInProgress())
        return "History busy";
    if (!strcmp(name, "list_shots"))
        return listShots(store, args, data);
    if (!strcmp(name, "get_shot"))
        return getShot(store, args, data);
    if (!strcmp(name, "delete_shot"))
        return deleteShot(store, args, data, busy);
    if (strcmp(name, "update_shot_notes") || !validText(args["id"], 10))
        return "Invalid shot arguments";
    using Entries = std::array<ShotIndexEntry, window>;
    std::unique_ptr<Entries> entries(new (std::nothrow) Entries);
    if (!entries)
        return "Out of memory";
    // Keep lookup, snapshot and patch commit together with respect to WebUI edits and deletion.
    std::lock_guard<std::mutex> lock(store.getNotesLock());
    const size_t count = store.readRecentEntries(entries->data(), entries->size());
    for (size_t i = 0; i < count; ++i) {
        if (shotId((*entries)[i]) == args["id"].as<const char *>())
            return update(store, (*entries)[i], args["patch"].as<JsonObjectConst>(), data, busy);
    }
    return "Shot not found in recent history";
}
} // namespace mcp::history_detail
