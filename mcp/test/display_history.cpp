#include "../../src/display/plugins/McpHistory.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <thread>

struct Log {
    ShotLogHeader header{};
    ShotLogSample sample{};
    bool seek(size_t offset) const { return offset == sizeof header; }
    explicit operator bool() const { return true; }
    size_t size() const { return sizeof header + sizeof sample; }
    size_t read(uint8_t *buf, size_t n) const {
        if (n == sizeof header)
            memcpy(buf, &header, n);
        else
            memcpy(buf, &sample, n);
        return n;
    }
};
struct Store {
  private:
    std::mutex notesMutex;

  public:
    bool checkingNotes = false;
    void checkWriterExcluded() {
        if (!checkingNotes)
            return;
        std::thread writer([this] {
            std::unique_lock<std::mutex> lock(notesMutex, std::try_to_lock);
            assert(!lock.owns_lock());
        });
        writer.join();
    }
    std::mutex &getNotesLock() { return notesMutex; }
    std::array<ShotIndexEntry, 21> entries{};
    std::array<JsonDocument, 21> notes;
    unsigned writes = 0;
    unsigned deletes = 0;
    bool logRemoved = false;
    bool deleteShot(uint32_t id) {
        ++deletes;
        logRemoved = true;
        if (failSave)
            return false;
        notes.at(id).clear();
        entries.at(id).flags |= SHOT_FLAG_DELETED;
        return true;
    }
    bool fail = false;
    bool failSave = false;
    bool isDeleteAllInProgress() const { return false; }
    Log openShotLog(uint32_t id) const {
        assert(id < entries.size());
        Log log;
        log.header.magic = SHOT_LOG_MAGIC;
        log.header.version = 8;
        log.header.headerSize = sizeof log.header;
        log.header.fieldsMask = SHOT_LOG_FIELDS_MASK_ALL;
        log.header.sampleCount = 1;
        return log;
    }
    size_t readRecentEntries(ShotIndexEntry *out, size_t limit, size_t offset = 0, std::optional<uint32_t> id = {}) const {
        size_t count = 0;
        for (auto &entry : entries) {
            if ((entry.flags & SHOT_FLAG_DELETED) || (id && *id != entry.id))
                continue;
            if (offset) {
                --offset;
                continue;
            }
            out[count++] = entry;
            if (count == limit)
                break;
        }
        return count;
    }
    bool readNotesSnapshot(uint32_t id, JsonDocument &doc) {
        checkWriterExcluded();
        assert(id < notes.size());
        return !fail && doc.set(notes[id]);
    }
    bool saveIndexedNotes(uint32_t id, const JsonDocument &doc) {
        checkWriterExcluded();
        ++writes;
        return !failSave && notes[id].set(doc);
    }
};

struct HistoryTest {
    Store store;
    JsonDocument result;
    bool busy = false;

    void checkSummary() {
        for (unsigned i = 0; i < 21; ++i)
            store.entries[i].id = i;
        store.entries[1].rating = 5;
        store.entries[2].rating = 5;
        store.entries[1].volume = 360;
        store.notes[0]["beanType"] = "A";
        store.notes[1]["beanType"] = "A";
        store.notes[2]["beanType"] = "B";
        store.notes[1]["doseIn"] = "18";
        store.notes[1]["extra"]["keep"] = 42;
        store.entries[1].avgTemp = 934;
        store.entries[1].maxPressure = 87;
        mcp::history_detail::writeSummary(result.to<JsonObject>(), store.entries[1]);
        assert(result["id"] == "1" && result["weightG"] == 36 && result["rating"] == 5);
        assert(result["avgTempC"] == 93.4 && result["maxPressureBar"] == 8.7);
        assert(result["beanType"].isUnbound());
    }

    const char *call(const char *name, const char *json) {
        JsonDocument args;
        assert(!deserializeJson(args, json));
        return mcp::history_detail::run(store, name, args.as<JsonObjectConst>(), result.to<JsonObject>(),
                                        [this]() { return busy; });
    }

    void checkPagination() {
        assert(!call("list_shots", "{}"));
        assert(result["shots"].size() == 10 && result["nextOffset"] == 10);
        assert(result["shots"][1]["beanType"].isUnbound());
        assert(!call("list_shots", R"({"includeNotes":true,"limit":20})"));
        assert(result["shots"][1]["doseIn"] == "18" && result["nextOffset"] == 20);
        assert(!call("list_shots", R"({"offset":20})"));
        assert(result["shots"][0]["id"] == "20" && result["nextOffset"].isUnbound());
        assert(!call("list_shots", R"({"offset":4294967295})") && result["shots"].size() == 0);
    }

    void checkLookup() {
        assert(!call("get_shot", "{}") && result["id"] == "0" && result["points"].isUnbound() && result["notes"].isUnbound());
        store.notes[20]["notes"] = "full text";
        store.checkingNotes = true;
        assert(!call("get_shot", R"({"id":"20","includeCurve":true,"includeNotes":true})"));
        store.checkingNotes = false;
        assert(result["notes"]["notes"] == "full text" && result["points"].size() == 1 && result["phases"].is<JsonArray>());
        for (auto bad : {R"({"id":"1x"})", R"({"id":"4294967296"})", R"({"id":"-1"})", R"({"id":"21"})"})
            assert(call("get_shot", bad));
        store.entries[1].flags = SHOT_FLAG_DELETED;
        assert(call("get_shot", R"({"id":"1"})"));
        assert(!call("list_shots", R"({"offset":1})") && result["shots"][0]["id"] == "2");
        store.entries[1].flags = 0;
    }

    void checkSizeLimit() {
        for (auto &notes : store.notes) {
            notes["beanType"] = std::string(96, 'a');
            notes["grindSetting"] = std::string(96, '"');
            notes["balanceTaste"] = std::string(96, 'b');
        }
        assert(!call("list_shots", R"({"limit":20,"includeNotes":true})"));
        const auto next = result["nextOffset"].as<unsigned>();
        assert(next > 0 && next < 20 && next == result["shots"].size() && measureJson(result) <= 8192);
        assert(!call("list_shots", ("{\"offset\":" + std::to_string(next) + "}").c_str()));
        assert(result["shots"][0]["id"] == std::to_string(next));
    }

    void checkNotes() {
        store.notes[3].clear();
        const char *edit = "update_shot_notes";
        assert(call(edit, R"({"id":"20","patch":{"rating":4}})"));
        assert(call(edit, R"({"patch":{"rating":4}})"));
        for (auto bad : {R"({"id":"1","patch":{}})", R"({"id":"1","patch":{"id":"2"}})", R"({"id":"1","patch":{"rating":6}})",
                         R"({"id":"1","patch":{"rating":true}})", R"({"id":"1","patch":{"beanType":"A\u0000B"}})",
                         R"({"id":"1","patch":{"doseOut":"36g"}})", R"({"id":"1","patch":{"notes":[]}})",
                         R"({"id":"../1","patch":{"rating":3}})"})
            assert(call(edit, bad));
        JsonDocument fields;
        fields["notes"] = "Café\n";
        assert(mcp::history_detail::validPatch(fields.as<JsonObjectConst>()));
        fields["notes"] = "\xed\xa0\x80";
        assert(!mcp::history_detail::validPatch(fields.as<JsonObjectConst>()));
        fields["notes"] = "";
        assert(mcp::history_detail::validPatch(fields.as<JsonObjectConst>()));
        const char *patch = R"({"id":"1","patch":{"doseOut":"36","rating":4,"notes":"good"}})";
        store.fail = true;
        assert(call(edit, patch));
        store.fail = false;
        busy = true;
        assert(call(edit, patch) && store.writes == 0);
        busy = false;
        store.notes[1]["rating"] = 3;
        store.checkingNotes = true;
        assert(!call(edit, patch));
        store.checkingNotes = false;
        assert(result.size() == 2 && result["saved"] == true && result["id"] == "1");
        assert(store.writes == 1 && store.notes[1]["rating"] == 4 && store.notes[1]["extra"]["keep"] == 42);
        assert(store.notes[1]["ratio"] == "2.00" && store.notes[1]["notes"] == "good");
        store.entries[3].flags = SHOT_FLAG_HAS_NOTES;
        assert(call(edit, R"({"id":"3","patch":{"rating":5}})"));
        assert(store.writes == 1);
        store.entries[3].flags = 0;
        assert(!call(edit, R"({"id":"2","patch":{"notes":"Good"}})"));
        assert(store.notes[2]["rating"] == 5);
        assert(!call(edit, R"({"id":"3","patch":{"rating":5}})"));
        assert(store.notes[3]["rating"] == 5 && store.writes == 3);
        store.failSave = true;
        assert(call(edit, patch) && store.writes == 4 && result["saved"].isNull());
    }

    void checkRawSamples() {
        assert(!call("get_shot", R"({"id":"20","rawOffset":0})"));
        assert(result["samples"].size() == 1 && result["columns"].size() == 14 && result["notes"].isUnbound());
        assert(call("get_shot", R"({"rawOffset":0,"includeNotes":true})"));
        assert(call("get_shot", R"({"rawOffset":1})"));
    }

    void checkDeletion() {
        const char *remove = "delete_shot";
        for (auto bad : {R"({"id":"20"})", R"({"id":"latest","confirmId":"latest"})", R"({"id":"20","confirmId":"21"})",
                         R"({"id":"020","confirmId":"020"})", R"({"id":"30","confirmId":"30"})"})
            assert(call(remove, bad));
        const char *confirmed = R"({"id":"20","confirmId":"20"})";
        busy = true;
        assert(call(remove, confirmed) && store.deletes == 0);
        busy = false;
        assert(call(remove, confirmed) && store.deletes == 1);
        assert(store.logRemoved && !store.notes[20].isNull() && !(store.entries[20].flags & SHOT_FLAG_DELETED));
        store.failSave = false;
        assert(!call(remove, confirmed) && result["deleted"] == true && result["id"] == "20");
        assert(store.notes[20].isNull());
        assert(call(remove, confirmed) && store.deletes == 2);
    }
};

int main() {
    HistoryTest test;
    test.checkSummary();
    test.checkPagination();
    test.checkLookup();
    test.checkSizeLimit();
    test.checkNotes();
    test.checkRawSamples();
    test.checkDeletion();
}
