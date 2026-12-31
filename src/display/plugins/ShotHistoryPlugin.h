#ifndef SHOTHISTORYPLUGIN_H
#define SHOTHISTORYPLUGIN_H

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <atomic>
#include <display/core/Plugin.h>
#include <display/core/utils.h>
#include <display/models/shot_log_format.h>
#include <mutex>
#include <optional>

constexpr size_t SHOT_HISTORY_INTERVAL = 100;
constexpr size_t MIN_FREE_SPACE_BYTES = 500 * 1024;         // 500 KB reserved free space
constexpr unsigned long EXTENDED_RECORDING_DURATION = 3000; // 3 seconds
constexpr unsigned long WEIGHT_STABILIZATION_TIME = 1000;   // 1 second
constexpr float WEIGHT_STABILIZATION_THRESHOLD = 0.1f;      // 0.1g threshold

class ShotHistoryPlugin : public Plugin {
  public:
    ShotHistoryPlugin() = default;

    void setup(Controller *controller, PluginManager *pluginManager) override;
    void loop() override {
        // event-driven, nothing to poll
    }

    void record();

    void handleRequest(JsonDocument &request, JsonDocument &response);

    // Index management methods
    bool appendToIndex(const ShotIndexEntry &entry);
    File openShotLog(uint32_t id) const;
    std::mutex &getNotesLock() { return notesMutex; }
    // Caller holds getNotesLock() across the entire read or read-modify-write operation.
    bool readNotesSnapshot(uint32_t id, JsonDocument &notes);
    bool saveIndexedNotes(uint32_t id, const JsonDocument &notes, bool markUnrated = true);
    bool markIndexDeleted(uint32_t shotId);
    bool deleteShot(uint32_t shotId);
    // Removes every shot log and notes file under /h and resets the index; false when anything could not be removed
    bool deleteAllHistory(size_t &deleted);
    // Runs deleteAllHistory on its own task and reports via evt:history-delete-all; returns an error text when refused
    const char *startAsyncDeleteAll();
    // Body of the delete-all task; the simulator spawns no tasks and pumps it from its main loop
    void runDeleteAll();
    bool isDeleteAllInProgress() const { return deleteAllInProgress; }
    void rebuildIndex();
    void startAsyncRebuild();
    bool ensureIndexExists();

    // Read up to maxCount most recent non-deleted index entries, newest first.
    // Returns the number of entries written to outEntries.
    size_t readRecentEntries(ShotIndexEntry *outEntries, size_t maxCount, size_t offset = 0,
                             std::optional<uint32_t> id = std::nullopt);

  private:
    // Index helper functions
    template <typename Update> bool updateLiveEntries(uint32_t shotId, bool allowMissing, Update update);
    bool readIndexHeader(File &indexFile, ShotIndexHeader &header);
    int findEntryPosition(File &indexFile, const ShotIndexHeader &header, uint32_t shotId);
    bool appendWithNotes(ShotIndexEntry &entry, std::optional<float> completedDose = std::nullopt);
    // MCP patches and recorder finalization span multiple file and index operations.
    std::mutex notesMutex;
    std::optional<uint32_t> pendingEntry;

    void startRecording();

    uint16_t getSystemInfo(); // Helper to pack system state bits

    unsigned long getTime();

    void endRecording();
    void endExtendedRecording();
    void cleanupHistory();
    size_t getFreeSpace();

    float selectWeightFlow() const;
    void recordPhaseTransition(uint8_t phaseNumber, const String &phaseName, uint16_t sampleIndex,
                               uint8_t reason); // Helper for phase transitions

    Controller *controller = nullptr;
    PluginManager *pluginManager = nullptr;
    FS *fs = &LittleFS;
    String currentId = "";
    bool isFileOpen = false;
    File currentFile;
    ShotLogHeader header{};
    uint32_t sampleCount = 0;
    uint8_t ioBuffer[4096];
    size_t ioBufferPos = 0; // bytes used

    bool recording = false;
    bool extendedRecording = false;
    bool shotStartedVolumetric = false; // Track initial volumetric mode
    double currentBrewDelay = 0.0;      // Brew delay (ms) the active shot was started with
    float shotDose = 0.0f;              // Dose (g) of the brew process's profile snapshot; captured at brew end
    unsigned long shotStart = 0;
    unsigned long extendedRecordingStart = 0;
    unsigned long lastWeightChangeTime = 0;
    float currentTemperature = 0.0f;
    float currentActiveWeight = 0.0f;
    float lastStableWeight = 0.0f;
    float lastActiveWeight = 0.0f;
    float currentActiveFlow = 0.0f;
    float currentEstimatedWeight = 0.0f;
    float currentScaleFlow = 0.0f;       // native flow from the BLE scale (g/s)
    unsigned long lastScaleFlowTime = 0; // millis() of the last native flow update
    float currentPuckResistance = 0.0f;
    float maxRecordedWeight = 0.0f;
    String currentProfileId;
    String currentProfileName;

    // Phase transition tracking (v5+)
    uint8_t lastRecordedPhase = 0xFF; // Invalid initial value to detect first phase
    uint8_t finalExitReason = 0;      // Reason the shot ended (PhaseExitReason); captured at brew end

    // Running aggregates for the current shot, used to populate the index
    // entry at completion without re-parsing the .slog file (see record()).
    uint32_t tempSumScaled = 0; // sum of sample.ct (°C * 10)
    uint32_t tempSampleCount = 0;
    uint16_t maxPressureScaled = 0; // max of sample.cp (bar * 10)
    uint32_t flowSumScaled = 0;     // sum of positive sample.fl (ml/s * 100)
    uint32_t positiveFlowCount = 0;

    // Async rebuild state
    bool rebuildInProgress = false;
    std::atomic<bool> deleteAllInProgress{false};

    xTaskHandle taskHandle;
    void flushBuffer();
    static void loopTask(void *arg);
};

extern ShotHistoryPlugin ShotHistory;

#endif // SHOTHISTORYPLUGIN_H
