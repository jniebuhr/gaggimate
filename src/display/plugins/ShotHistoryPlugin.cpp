#include "ShotHistoryPlugin.h"

#include <LittleFS.h>
#include <SD_MMC.h>
#include <cmath>
#include <display/core/Controller.h>
#include <display/core/ProfileManager.h>
#include <display/core/process/BrewProcess.h>
#include <display/core/utils.h>
#include <display/models/shot_log_format.h>
#include <display/util/FsUtil.h>
#include <display/util/PsramAllocator.h>
#include <optional>

namespace {
constexpr float TEMP_SCALE = 10.0f;
constexpr float PRESSURE_SCALE = 10.0f;
constexpr float FLOW_SCALE = 100.0f;
constexpr float WEIGHT_SCALE = 10.0f;
constexpr float RESISTANCE_SCALE = 100.0f;

constexpr uint16_t TEMP_MAX_VALUE = 2000;    // 200.0 °C
constexpr uint16_t PRESSURE_MAX_VALUE = 200; // 20.0 bar
constexpr uint16_t WEIGHT_MAX_VALUE = 10000; // 1000.0 g
constexpr uint16_t RESISTANCE_MAX_VALUE = 0xFFFF;
constexpr int16_t FLOW_MIN_VALUE = -2000; // -20.00 ml/s
constexpr int16_t FLOW_MAX_VALUE = 2000;  //  20.00 ml/s

// Largest believable change in scale weight within one sample interval. A real
// espresso never adds >5 g in 250 ms (that is already 20 ml/s, the saturation
// point of the vf field); anything larger is a scale/BLE glitch and must not be
// folded into the flow EMA, where a single bad reading would otherwise pin vf at
// the ±20 floor for seconds while the EMA bleeds off. See GM-110.
constexpr float MAX_PLAUSIBLE_WEIGHT_DELTA = 5.0f; // grams per sample

// Native scale flow older than this is ignored and vf falls back to the derived flow.
constexpr unsigned long SCALE_FLOW_STALE_MS = 1000;

uint16_t encodeUnsigned(float value, float scale, uint16_t maxValue) {
    if (!std::isfinite(value)) {
        return 0;
    }
    float scaled = value * scale;
    if (scaled < 0.0f) {
        scaled = 0.0f;
    }
    scaled += 0.5f;
    uint32_t fixed = static_cast<uint32_t>(scaled);
    if (fixed > maxValue) {
        fixed = maxValue;
    }
    return static_cast<uint16_t>(fixed);
}

int16_t encodeSigned(float value, float scale, int16_t minValue, int16_t maxValue) {
    if (!std::isfinite(value)) {
        return 0;
    }
    float scaled = value * scale;
    if (scaled >= 0.0f) {
        scaled += 0.5f;
    } else {
        scaled -= 0.5f;
    }
    int32_t fixed = static_cast<int32_t>(scaled);
    if (fixed < minValue) {
        fixed = minValue;
    }
    if (fixed > maxValue) {
        fixed = maxValue;
    }
    return static_cast<int16_t>(fixed);
}

bool readEntryAtPosition(File &indexFile, size_t position, ShotIndexEntry &entry) {
    if (!indexFile.seek(position, SeekSet) ||
        indexFile.read(reinterpret_cast<uint8_t *>(&entry), sizeof(entry)) != sizeof(entry)) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to read entry at position %zu", position);
        return false;
    }
    return true;
}

String padId(String id, int length = 6) {
    while (id.length() < length) {
        id = "0" + id;
    }
    return id;
}

// Notes sit next to their .slog under the same padded id
String notesPath(uint32_t id) { return "/h/" + padId(String(id)) + ".json"; }

// Firmware since the shot index (#449) keyed notes by the unpadded id the web UI sends
String legacyNotesPath(uint32_t id) { return "/h/" + String(id) + ".json"; }

bool removeShotNotes(FS &store, uint32_t id) {
    const String notes = notesPath(id);
    const String backup = notes + ".bak";
    const String staging = notes + ".tmp";
    bool ok = true;
    for (const String &path : {backup, staging, legacyNotesPath(id), notes}) {
        if (store.exists(path) && !store.remove(path))
            ok = false;
    }
    return ok;
}

// Returns the canonical notes path, moving a legacy unpadded-id file onto it (the UI has shown that one since #449)
String resolveNotesPath(FS &store, uint32_t id) {
    String path = notesPath(id);
    String legacy = legacyNotesPath(id);
    if (legacy != path && store.exists(legacy)) {
        store.remove(path);
        if (!store.rename(legacy.c_str(), path.c_str())) {
            return legacy;
        }
    }
    return fs_util::jsonReadPath(store, path);
}

std::optional<uint32_t> requestShotId(JsonVariantConst value) {
    if (value.is<uint32_t>())
        return value.as<uint32_t>();
    const auto text = value.as<JsonString>();
    if (!text || !text.size() || text.size() > 10 || strspn(text.c_str(), "0123456789") != text.size())
        return std::nullopt;
    const auto number = strtoull(text.c_str(), nullptr, 10);
    if (number > UINT32_MAX)
        return std::nullopt;
    return static_cast<uint32_t>(number);
}

bool saveNotes(FS &store, uint32_t id, const JsonDocument &notes) {
    const String path = notesPath(id);
    if (!fs_util::saveJson(store, path, notes))
        return false;
    // Legacy files take precedence on reads. Retire one only after the canonical copy is complete.
    const String legacy = legacyNotesPath(id);
    return legacy == path || !store.exists(legacy) || store.remove(legacy);
}

uint16_t notesVolume(const JsonDocument &notes) {
    float doseOut = notes["doseOut"].is<String>() ? notes["doseOut"].as<String>().toFloat() : 0;
    return doseOut > 0 ? encodeUnsigned(doseOut, WEIGHT_SCALE, WEIGHT_MAX_VALUE) : 0;
}

bool loadNotes(FS &store, uint32_t id, JsonDocument &notes) {
    const String path = resolveNotesPath(store, id);
    notes.clear();
    if (!store.exists(path))
        return true;
    File file = store.open(path, "r");
    return file && !deserializeJson(notes, file) && notes.is<JsonObject>();
}

bool writeEntryAtPosition(File &indexFile, size_t position, const ShotIndexEntry &entry) {
    if (!indexFile.seek(position, SeekSet) ||
        indexFile.write(reinterpret_cast<const uint8_t *>(&entry), sizeof(entry)) != sizeof(entry)) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to write entry at position %zu", position);
        return false;
    }
    return true;
}
} // namespace

ShotHistoryPlugin ShotHistory;

void ShotHistoryPlugin::setup(Controller *c, PluginManager *pm) {
    controller = c;
    pluginManager = pm;
    if (controller->isSDCard()) {
        fs = &SD_MMC;
        ESP_LOGI("ShotHistoryPlugin", "Logging shot history to SD card");
    }
    pm->on("controller:brew:start", [this](Event const &) { startRecording(); });
    pm->on("controller:brew:end", [this](Event const &) { endRecording(); });
    pm->on("controller:brew:clear", [this](Event const &) { endExtendedRecording(); });
    pm->on("controller:volumetric-measurement:estimation:change",
           [this](Event const &event) { currentEstimatedWeight = event.getFloat("value"); });
    pm->on("controller:volumetric-measurement:active:change",
           [this](Event const &event) { currentActiveWeight = event.getFloat("value"); });
    pm->on("controller:volumetric-measurement:scale-flow:change", [this](Event const &event) {
        currentScaleFlow = event.getFloat("value");
        lastScaleFlowTime = millis();
    });
    pm->on("boiler:currentTemperature:change", [this](Event const &event) { currentTemperature = event.getFloat("value"); });
    pm->on("pump:puck-resistance:change", [this](Event const &event) { currentPuckResistance = event.getFloat("value"); });
    // Initialize rebuild state
    rebuildInProgress = false;
    // Leftover from the abandoned separate recent-shots index; aggregates now live in index.bin.
    if (fs->exists("/h/recent.bin")) {
        fs->remove("/h/recent.bin");
    }
    xTaskCreatePinnedToCore(loopTask, "ShotHistoryPlugin::loop", configMINIMAL_STACK_SIZE * 6, this, 1, &taskHandle, 0);
}

// Prefer the scale's native flow, or puck flow when the weight is itself the flow estimate; else the derived EMA.
float ShotHistoryPlugin::selectWeightFlow() const {
    const VolumetricMeasurementSource source = controller->getEffectiveScaleSource();
    if (source == VolumetricMeasurementSource::BLUETOOTH && lastScaleFlowTime != 0 &&
        millis() - lastScaleFlowTime < SCALE_FLOW_STALE_MS) {
        return currentScaleFlow;
    }
    if (source == VolumetricMeasurementSource::FLOW_ESTIMATION) {
        return controller->getCurrentPuckFlow();
    }
    return currentActiveFlow;
}

void ShotHistoryPlugin::record() {
    bool shouldRecord = recording || extendedRecording;

    if (shouldRecord && (controller->getMode() == MODE_BREW || extendedRecording)) {
        if (!isFileOpen) {
            if (!fs->exists("/h")) {
                fs->mkdir("/h");
            }
            currentFile = fs->open("/h/" + currentId + ".slog", FILE_WRITE);
            if (currentFile) {
                {
                    std::lock_guard<std::mutex> lock(notesMutex);
                    pendingEntry = currentId.toInt();
                    isFileOpen = true;
                }
                // Prepare header
                memset(&header, 0, sizeof(header));
                header.magic = SHOT_LOG_MAGIC;
                header.version = SHOT_LOG_VERSION;
                header.reserved0 = (uint8_t)SHOT_LOG_SAMPLE_SIZE; // record sample size actually used
                header.headerSize = SHOT_LOG_HEADER_SIZE;
                header.sampleInterval = SHOT_LOG_SAMPLE_INTERVAL_MS;
                header.fieldsMask = SHOT_LOG_FIELDS_MASK_ALL;
                header.startEpoch = getTime();
                currentProfileId.toCharArray(header.profileId, sizeof(header.profileId));
                currentProfileName.toCharArray(header.profileName, sizeof(header.profileName));
                header.phaseTransitionCount = 0; // Initialize phase transition count
                // Brew delay (ms) the shot ran with; round and clamp into the uint16_t field
                double delayMs = currentBrewDelay > 0.0 ? currentBrewDelay + 0.5 : 0.0;
                header.brewDelayMs = delayMs > 65535.0 ? 65535 : static_cast<uint16_t>(delayMs);
                // Write header placeholder
                currentFile.write(reinterpret_cast<const uint8_t *>(&header), sizeof(header));
            }
        }
        // Derived weight flow (vf fallback, see selectWeightFlow): derive from the same non-negative weight we
        // store in sample.v so the two can never disagree, and skip the EMA update
        // on an implausible single-sample jump so one bad scale reading cannot
        // saturate vf for seconds. See GM-110.
        const float activeWeight = currentActiveWeight > 0.0f ? currentActiveWeight : 0.0f;
        const float activeDiff = activeWeight - lastActiveWeight;
        const bool plausibleActiveDelta = fabsf(activeDiff) <= MAX_PLAUSIBLE_WEIGHT_DELTA;
        if (plausibleActiveDelta) {
            const float activeFlow = activeDiff / (SHOT_LOG_SAMPLE_INTERVAL_MS / 1000.0f);
            currentActiveFlow = currentActiveFlow * 0.75f + activeFlow * 0.25f;
        }
        lastActiveWeight = activeWeight;

        ShotLogSample sample{};
        // Capture when this sampling pass actually runs. Older formats inferred
        // time from sampleCount, which compressed the chart whenever task/SD
        // overhead made the nominal 250 ms loop run late.
        sample.t = millis() - shotStart;
        sample.tt = encodeUnsigned(controller->getTargetTemp(), TEMP_SCALE, TEMP_MAX_VALUE);
        sample.ct = encodeUnsigned(currentTemperature, TEMP_SCALE, TEMP_MAX_VALUE);
        sample.tp = encodeUnsigned(controller->getTargetPressure(), PRESSURE_SCALE, PRESSURE_MAX_VALUE);
        sample.cp = encodeUnsigned(controller->getCurrentPressure(), PRESSURE_SCALE, PRESSURE_MAX_VALUE);
        sample.fl = encodeSigned(controller->getCurrentPumpFlow(), FLOW_SCALE, FLOW_MIN_VALUE, FLOW_MAX_VALUE);
        sample.tf = encodeSigned(controller->getTargetFlow(), FLOW_SCALE, FLOW_MIN_VALUE, FLOW_MAX_VALUE);
        sample.pf = encodeSigned(controller->getCurrentPuckFlow(), FLOW_SCALE, FLOW_MIN_VALUE, FLOW_MAX_VALUE);
        sample.vf = encodeSigned(selectWeightFlow(), FLOW_SCALE, FLOW_MIN_VALUE, FLOW_MAX_VALUE);
        sample.v = encodeUnsigned(activeWeight, WEIGHT_SCALE, WEIGHT_MAX_VALUE);
        sample.ev = encodeUnsigned(currentEstimatedWeight, WEIGHT_SCALE, WEIGHT_MAX_VALUE);
        sample.pr = encodeUnsigned(currentPuckResistance, RESISTANCE_SCALE, RESISTANCE_MAX_VALUE);
        sample.si = getSystemInfo(); // Pack system state information
        sample.wp = encodeUnsigned(controller->getCurrentWaterPumped(), WEIGHT_SCALE, WEIGHT_MAX_VALUE);
        // Apply the same spike rejection to the final-weight maximum. A real
        // sustained step is accepted on the following stable sample, whereas a
        // one-sample excursion cannot permanently inflate the shot total.
        if (plausibleActiveDelta && activeWeight > maxRecordedWeight) {
            maxRecordedWeight = activeWeight;
        }

        // Track phase transitions
        if (controller->getMode() == MODE_BREW) {
            // Deref under the process lock — other tasks delete the process at any time (GM-147).
            std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
            Process *process = controller->getProcess();
            if (process != nullptr && process->getType() == MODE_BREW) {
                auto *brewProcess = static_cast<BrewProcess *>(process);
                uint8_t currentPhase = static_cast<uint8_t>(brewProcess->phaseIndex);

                // Check for phase transition
                if (currentPhase != lastRecordedPhase) {
                    recordPhaseTransition(currentPhase, brewProcess->currentPhase.name, sampleCount,
                                          static_cast<uint8_t>(brewProcess->lastExitReason));
                    lastRecordedPhase = currentPhase;
                }
            }
        }

        if (isFileOpen) {
            if (ioBufferPos + sizeof(sample) > sizeof(ioBuffer)) {
                flushBuffer();
            }
            memcpy(ioBuffer + ioBufferPos, &sample, sizeof(sample));
            ioBufferPos += sizeof(sample);
            sampleCount++;

            // Track running aggregates for the rolling recent-shots buffer.
            tempSumScaled += sample.ct;
            tempSampleCount++;
            if (sample.cp > maxPressureScaled) {
                maxPressureScaled = sample.cp;
            }
            if (sample.fl > 0) {
                flowSumScaled += sample.fl;
                positiveFlowCount++;
            }
        }

        // Check for weight stabilization during extended recording
        if (extendedRecording) {
            const unsigned long now = millis();

            bool canProcessWeight = (controller != nullptr);
            if (canProcessWeight) {
                canProcessWeight = controller->isVolumetricAvailable();
            }

            if (!canProcessWeight) {
                // If BLE connection is unstable, end extended recording early
                extendedRecording = false;
                return;
            }

            const float weightDiff = abs(currentActiveWeight - lastStableWeight);

            if (weightDiff < WEIGHT_STABILIZATION_THRESHOLD) {
                if (lastWeightChangeTime == 0) {
                    lastWeightChangeTime = now;
                }
                // Weight has been stable for the threshold time, stop extended recording
                if (now - lastWeightChangeTime >= WEIGHT_STABILIZATION_TIME) {
                    extendedRecording = false;
                }
            } else {
                // Weight changed, reset stabilization timer
                lastWeightChangeTime = 0;
                lastStableWeight = currentActiveWeight;
            }

            // Also stop extended recording after maximum duration
            if (now - extendedRecordingStart >= EXTENDED_RECORDING_DURATION) {
                extendedRecording = false;
            }
        }
    }
    if (!recording && !extendedRecording && isFileOpen) {
        flushBuffer();
        // Patch header with sampleCount and duration
        header.sampleCount = sampleCount;
        header.durationMs = millis() - shotStart;
        header.finalExitReason = finalExitReason; // why the shot ended (last phase exit or manual abort)
        float finalWeight = maxRecordedWeight;
        header.finalWeight = finalWeight > 0.0f ? encodeUnsigned(finalWeight, WEIGHT_SCALE, WEIGHT_MAX_VALUE) : 0;
        currentFile.seek(0, SeekSet);
        currentFile.write(reinterpret_cast<const uint8_t *>(&header), sizeof(header));
        currentFile.close();
        {
            std::lock_guard<std::mutex> lock(notesMutex);
            isFileOpen = false;
        }
        pluginManager->trigger("history:shot:recorded"); // final weight and pumped water are written
        unsigned long duration = header.durationMs;
        if (duration <= 7500) { // Exclude failed shots and flushes
            std::lock_guard<std::mutex> lock(notesMutex);
            const auto id = static_cast<uint32_t>(currentId.toInt());
            pendingEntry.reset();
            const bool logRemoved = fs->remove("/h/" + currentId + ".slog");
            // Never reuse an ID with surviving notes, even if the storage device refused cleanup.
            if (!logRemoved || !removeShotNotes(*fs, id))
                controller->getSettings().setHistoryIndex(controller->getSettings().getHistoryIndex() + 1);
        } else {
            controller->getSettings().setHistoryIndex(controller->getSettings().getHistoryIndex() + 1);
            cleanupHistory();

            // Always create a complete index entry via upsert.
            // If an early entry exists, it gets overwritten with final data.
            // If no early entry exists, a new one is appended.
            ShotIndexEntry indexEntry{};
            indexEntry.id = currentId.toInt();
            indexEntry.timestamp = header.startEpoch;
            indexEntry.duration = header.durationMs;
            indexEntry.volume = header.finalWeight;
            indexEntry.flags = SHOT_FLAG_COMPLETED;
            strncpy(indexEntry.profileId, header.profileId, sizeof(indexEntry.profileId) - 1);
            indexEntry.profileId[sizeof(indexEntry.profileId) - 1] = '\0';
            strncpy(indexEntry.profileName, header.profileName, sizeof(indexEntry.profileName) - 1);
            indexEntry.profileName[sizeof(indexEntry.profileName) - 1] = '\0';
            indexEntry.avgTemp = tempSampleCount ? static_cast<uint16_t>(tempSumScaled / tempSampleCount) : 0;
            indexEntry.maxPressure = maxPressureScaled;
            indexEntry.avgFlow = positiveFlowCount ? static_cast<uint16_t>(flowSumScaled / positiveFlowCount) : 0;

            if (!appendWithNotes(indexEntry, shotDose)) {
                ESP_LOGE("ShotHistoryPlugin", "Failed to add completed shot %u to index", indexEntry.id);
                return;
            }

            // Notify clients the shot is actually persisted. The brew process's
            // isActive/isFinished state (used elsewhere for UI) can go inactive
            // well before extended recording (BLE scale weight settling, see
            // endRecording()) finishes writing this entry, so the dashboard
            // listens for this event instead of inferring timing from that state.
            if (pluginManager) {
                Event savedEvent;
                savedEvent.id = "evt:history-shot-saved";
                savedEvent.setInt("id", indexEntry.id);
                savedEvent.setFloat("measuredWeight", header.finalWeight / WEIGHT_SCALE);
                pluginManager->trigger(savedEvent);
            }
        }
    }
}

bool ShotHistoryPlugin::appendWithNotes(ShotIndexEntry &entry, std::optional<float> completedDose) {
    std::lock_guard<std::mutex> lock(notesMutex);
    JsonDocument notes(&psramAllocator);
    const bool readable = loadNotes(*fs, entry.id, notes);
    if (readable && !notes.isNull()) {
        entry.flags |= SHOT_FLAG_HAS_NOTES;
        entry.rating = notes["rating"].as<uint8_t>();
        const auto volume = notesVolume(notes);
        if (volume > 0)
            entry.volume = volume;
    }
    // Only the recorder completes a pending entry. A rebuild must never write notes.
    if (completedDose.has_value()) {
        if (readable && *completedDose > 0.0f && (notes["doseIn"].isNull() || notes["doseIn"].as<String>().isEmpty())) {
            notes["doseIn"] = String(*completedDose, 1);
            if (saveNotes(*fs, entry.id, notes))
                entry.flags |= SHOT_FLAG_HAS_NOTES;
        }
        pendingEntry.reset();
    }
    return appendToIndex(entry);
}

void ShotHistoryPlugin::startRecording() {
    {
        // Deref under the process lock — other tasks delete the process at any time (GM-147).
        std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
        Process *process = controller->getProcess();
        if (!process || process->getType() != MODE_BREW)
            return;
        const auto *brewProcess = static_cast<BrewProcess *>(process);
        if (brewProcess->isUtility())
            return;
        currentProfileId = brewProcess->profile.id;
        currentProfileName = brewProcess->profile.label;
        shotStartedVolumetric = brewProcess->target == ProcessTarget::VOLUMETRIC;
        currentBrewDelay = brewProcess->brewDelay;
    }
    currentId = padId(String(controller->getSettings().getHistoryIndex()));
    shotStart = millis();
    lastWeightChangeTime = 0;
    extendedRecordingStart = 0;
    currentActiveWeight = 0.0f;
    lastStableWeight = 0.0f;
    currentEstimatedWeight = 0.0f;
    currentActiveFlow = 0.0f;
    lastActiveWeight = 0.0f;
    maxRecordedWeight = 0.0f;
    recording = true;
    extendedRecording = false;
    sampleCount = 0;
    ioBufferPos = 0;
    tempSumScaled = 0;
    tempSampleCount = 0;
    maxPressureScaled = 0;
    flowSumScaled = 0;
    positiveFlowCount = 0;

    // Reset phase tracking for new shot
    lastRecordedPhase = 0xFF;                                      // Invalid value to detect first phase
    finalExitReason = static_cast<uint8_t>(PhaseExitReason::NONE); // Reset shot-end reason
    shotDose = 0.0f;
}

unsigned long ShotHistoryPlugin::getTime() {
    time_t now;
    time(&now);
    return now;
}

void ShotHistoryPlugin::endRecording() {
    // Capture how the shot ended: if the process ran to completion, reuse the last phase's exit reason;
    // if it was still running when stopped, the user aborted it. getLastProcess() is the just-ended brew
    // process here (deactivate() moves currentProcess -> lastProcess before firing controller:brew:end).
    if (controller != nullptr) {
        // Deref under the process lock — other tasks delete the process at any time (GM-147).
        std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
        Process *last = controller->getLastProcess();
        if (last != nullptr && last->getType() == MODE_BREW) {
            auto *brewProcess = static_cast<BrewProcess *>(last);
            PhaseExitReason reason =
                brewProcess->processPhase == ProcessPhase::FINISHED ? brewProcess->lastExitReason : PhaseExitReason::ABORTED;
            finalExitReason = static_cast<uint8_t>(reason);
            shotDose = brewProcess->profile.dose; // process copy, unaffected by later temporary adjustments
        }
    }

    if (recording && controller && controller->isVolumetricAvailable() && currentActiveWeight > 0) {
        // Start extended recording for any shot with active weight data
        extendedRecording = true;
        extendedRecordingStart = millis();
        lastStableWeight = currentActiveWeight;
        lastWeightChangeTime = 0;
    }

    // Notify clients immediately, without waiting for the history file write
    // (which can lag behind by the extended-recording window above). Pressure
    // and flow are already final at this point: the pump is off, so any
    // further samples recorded during extended recording have cp/fl at or
    // near zero and cannot change the running max/average.
    if (pluginManager) {
        Event statsEvent;
        statsEvent.id = "evt:shot-finished-stats";
        statsEvent.setFloat("maxPressure", maxPressureScaled > 0 ? maxPressureScaled / PRESSURE_SCALE : 0.0f);
        statsEvent.setFloat("avgFlow",
                            positiveFlowCount > 0 ? (flowSumScaled / static_cast<float>(positiveFlowCount)) / FLOW_SCALE : 0.0f);
        pluginManager->trigger(statsEvent);
    }

    recording = false;
}

void ShotHistoryPlugin::endExtendedRecording() {
    if (extendedRecording) {
        extendedRecording = false;
    }
}

void ShotHistoryPlugin::recordPhaseTransition(uint8_t phaseNumber, const String &phaseName, uint16_t sampleIndex,
                                              uint8_t reason) {
    // Only record if we have space and a valid header
    if (header.phaseTransitionCount >= 12 || !isFileOpen) {
        return;
    }

    PhaseTransition &transition = header.phaseTransitions[header.phaseTransitionCount];

    transition.sampleIndex = sampleIndex;
    transition.phaseNumber = phaseNumber;
    transition.transitionReason = reason; // PhaseExitReason for why the previous phase ended

    if (!phaseName.isEmpty()) {
        phaseName.toCharArray(transition.phaseName, sizeof(transition.phaseName));
    } else {
        // Fallback to generic name
        snprintf(transition.phaseName, sizeof(transition.phaseName), "Phase %d", phaseNumber + 1);
    }

    header.phaseTransitionCount++;

    ESP_LOGD("ShotHistoryPlugin", "Recorded phase transition to phase %d (%s) at sample %d", phaseNumber, transition.phaseName,
             sampleIndex);
}

uint16_t ShotHistoryPlugin::getSystemInfo() {
    uint16_t systemInfo = 0;

    // Bit 0: Shot started in volumetric mode
    if (shotStartedVolumetric) {
        systemInfo |= SYSTEM_INFO_SHOT_STARTED_VOLUMETRIC;
    }

    // Bit 1: Currently in volumetric mode (check current process if active)
    if (controller != nullptr) {
        // Deref under the process lock — other tasks delete the process at any time (GM-147).
        std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
        Process *process = controller->getProcess();
        if (process != nullptr && process->getType() == MODE_BREW) {
            auto *brewProcess = static_cast<BrewProcess *>(process);
            bool currentlyVolumetric = brewProcess->target == ProcessTarget::VOLUMETRIC &&
                                       brewProcess->currentPhase.hasVolumetricTarget() && controller->isVolumetricAvailable();
            if (currentlyVolumetric) {
                systemInfo |= SYSTEM_INFO_CURRENTLY_VOLUMETRIC;
            }
        }
    }

    // Bit 2: Bluetooth scale connected
    if (controller != nullptr && controller->isBluetoothScaleHealthy()) {
        systemInfo |= SYSTEM_INFO_BLUETOOTH_SCALE_CONNECTED;
    }

    // Bit 3: Volumetric available
    if (controller != nullptr && controller->isVolumetricAvailable()) {
        systemInfo |= SYSTEM_INFO_VOLUMETRIC_AVAILABLE;
    }

    // Bit 4: Extended recording active
    if (extendedRecording) {
        systemInfo |= SYSTEM_INFO_EXTENDED_RECORDING;
    }

    // Bits 5-7: Brew process/target state used by v6 analysis.
    if (controller != nullptr) {
        std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
        Process *process = controller->getProcess();
        if (process != nullptr && process->getType() == MODE_BREW) {
            systemInfo |= SYSTEM_INFO_PROCESS_IS_BREW;
            auto *brewProcess = static_cast<BrewProcess *>(process);
            if (brewProcess->target == ProcessTarget::VOLUMETRIC) {
                systemInfo |= SYSTEM_INFO_TARGET_IS_VOLUMETRIC;
            }
            if (brewProcess->currentPhase.hasVolumetricTarget()) {
                systemInfo |= SYSTEM_INFO_PHASE_HAS_VOLUMETRIC;
            }
        }
    }

    // Bit 8: Effective scale source connected/healthy (hardware or Bluetooth).
    if (controller != nullptr) {
        const VolumetricMeasurementSource activeSource = controller->getEffectiveScaleSource();
        if ((activeSource == VolumetricMeasurementSource::HARDWARE || activeSource == VolumetricMeasurementSource::BLUETOOTH) &&
            controller->isScaleSourceHealthy(activeSource)) {
            systemInfo |= SYSTEM_INFO_ACTIVE_SCALE_CONNECTED;
        }
    }

    return systemInfo;
}

void ShotHistoryPlugin::cleanupHistory() {
    size_t freeSpace = getFreeSpace();
    if (freeSpace > MIN_FREE_SPACE_BYTES) {
        return; // Enough space, nothing to do
    }

    // Collect and sort .slog files to find the oldest
    File directory = fs->open("/h");
    std::vector<String> slogFiles;
    String filename = directory.getNextFileName();
    while (filename != "") {
        if (filename.endsWith(".slog") && !fs_util::isHiddenPath(filename)) {
            slogFiles.push_back(filename);
        }
        filename = directory.getNextFileName();
    }
    directory.close();

    if (slogFiles.empty()) {
        return;
    }

    sort(slogFiles.begin(), slogFiles.end(), [](const String &a, const String &b) { return a < b; });

    // Remove oldest files one at a time until we have enough free space
    size_t removed = 0;
    for (size_t i = 0; i < slogFiles.size() && getFreeSpace() <= MIN_FREE_SPACE_BYTES; i++) {
        String fname = slogFiles[i];
        int start = fname.lastIndexOf('/') + 1;
        int end = fname.lastIndexOf('.');
        if (end <= start)
            continue;
        const uint32_t shotId = fname.substring(start, end).toInt();
        std::lock_guard<std::mutex> lock(notesMutex);
        // Keep the oldest log available for retry until its index rows are retired.
        if (!markIndexDeleted(shotId)) {
            ESP_LOGW("ShotHistoryPlugin", "Failed to retire %s after cleaning up %u shots", fname.c_str(), removed);
            return;
        }
        if (!fs->remove(fname)) {
            ESP_LOGW("ShotHistoryPlugin", "Could not remove %s", fname.c_str());
            continue;
        }
        if (!removeShotNotes(*fs, shotId))
            ESP_LOGW("ShotHistoryPlugin", "Could not remove all notes for %s", fname.c_str());
        removed++;
    }

    if (removed > 0) {
        ESP_LOGI("ShotHistoryPlugin", "Cleaned up %u old shots (free space: %u bytes)", removed, getFreeSpace());
    }
}

size_t ShotHistoryPlugin::getFreeSpace() {
    if (controller->isSDCard()) {
        uint64_t total = SD_MMC.totalBytes();
        uint64_t used = SD_MMC.usedBytes();
        uint64_t free = total > used ? (total - used) : 0;
        // Cap to size_t max for consistency
        return free > SIZE_MAX ? SIZE_MAX : static_cast<size_t>(free);
    }
    size_t total = LittleFS.totalBytes();
    size_t used = LittleFS.usedBytes();
    return total > used ? (total - used) : 0;
}

void ShotHistoryPlugin::handleRequest(JsonDocument &request, JsonDocument &response) {
    String type = request["tp"].as<String>();
    response["tp"] = String("res:") + type.substring(4);
    response["rid"] = request["rid"].as<String>();

    if (type == "req:history:delete") {
        const auto id = requestShotId(request["id"]);
        if (id && deleteShot(*id))
            response["msg"] = "Ok";
        else
            response["error"] = "Delete failed";
    } else if (type == "req:history:delete-all") {
        if (const char *error = startAsyncDeleteAll()) {
            response["error"] = error;
        } else {
            response["msg"] = "Delete started";
        }
    } else if (type == "req:history:notes:get") {
        auto id = request["id"].as<String>();
        JsonDocument notes(&psramAllocator);
        std::lock_guard<std::mutex> lock(notesMutex);
        loadNotes(*fs, id.toInt(), notes);
        response["notes"] = notes;
    } else if (type == "req:history:notes:save") {
        const auto id = requestShotId(request["id"]);
        JsonDocument notes; // explicit document: variant->const JsonDocument& is ambiguous on clang
        notes.set(request["notes"]);
        std::lock_guard<std::mutex> lock(notesMutex);
        if (id && saveIndexedNotes(*id, notes, false))
            response["msg"] = "Ok";
        else
            response["error"] = "Failed to save shot notes or index";
    } else if (type == "req:history:rebuild") {
        // Rebuild is now handled asynchronously by WebUIPlugin
        // This path shouldn't be reached, but handle it just in case
        response["msg"] = "Use async rebuild";
    }
}

File ShotHistoryPlugin::openShotLog(uint32_t id) const { return fs->open("/h/" + padId(String(id)) + ".slog", "r"); }

bool ShotHistoryPlugin::readNotesSnapshot(uint32_t id, JsonDocument &notes) {
    if (deleteAllInProgress)
        return false;
    // Same precedence as resolveNotesPath, but a preview must not migrate legacy files.
    String path = legacyNotesPath(id);
    if (!fs->exists(path))
        path = fs_util::jsonReadPath(*fs, notesPath(id));
    notes.clear();
    if (!fs->exists(path))
        return true;
    File file = fs->open(path, "r");
    const size_t size = file ? file.size() : 0;
    if (!size || size > 4096 || deserializeJson(notes, file) || !notes.is<JsonObject>())
        return false;
    while (file.position() < size) {
        int c = file.read();
        if (c != ' ' && c != '\n' && c != '\r' && c != '\t')
            return false;
    }
    return true;
}

void ShotHistoryPlugin::loopTask(void *arg) {
    auto *plugin = static_cast<ShotHistoryPlugin *>(arg);
    TickType_t lastWakeTime = xTaskGetTickCount();
    const TickType_t interval = pdMS_TO_TICKS(SHOT_LOG_SAMPLE_INTERVAL_MS);
    while (true) {
        plugin->record();

        // If record() ran past the next deadline, the measurements that should
        // have occurred during that gap cannot be recovered. Rebase the cadence
        // from now instead of running immediate catch-up passes with nearly
        // identical capture times. The v6 timestamps preserve the visible gap.
        const TickType_t now = xTaskGetTickCount();
        const TickType_t nextDeadline = lastWakeTime + interval;
        if (static_cast<int32_t>(now - nextDeadline) >= 0) {
            lastWakeTime = now;
        }

        // Keep the cadence tied to an absolute schedule so time spent in
        // record() does not accumulate into every subsequent interval.
        vTaskDelayUntil(&lastWakeTime, interval);
    }
}

void ShotHistoryPlugin::flushBuffer() {
    if (isFileOpen && ioBufferPos > 0) {
        currentFile.write(ioBuffer, ioBufferPos);
        ioBufferPos = 0;
    }
}

// Index management methods
bool ShotHistoryPlugin::ensureIndexExists() {
    if (fs->exists("/h/index.bin")) {
        // Validate existing index header
        File indexFile = fs->open("/h/index.bin", "r");
        if (indexFile) {
            ShotIndexHeader hdr{};
            bool valid =
                (indexFile.read(reinterpret_cast<uint8_t *>(&hdr), sizeof(hdr)) == sizeof(hdr) && hdr.magic == SHOT_INDEX_MAGIC);
            indexFile.close();
            if (valid) {
                return true;
            }
            ESP_LOGW("ShotHistoryPlugin", "Corrupt index file detected (bad magic), recreating");
            fs->remove("/h/index.bin");
        }
    }

    // Create new empty index
    File indexFile = fs->open("/h/index.bin", FILE_WRITE);
    if (!indexFile) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to create index file");
        return false;
    }

    ShotIndexHeader header{};
    header.magic = SHOT_INDEX_MAGIC;
    header.version = SHOT_INDEX_VERSION;
    header.entrySize = SHOT_INDEX_ENTRY_SIZE;
    header.entryCount = 0;
    header.nextId = controller->getSettings().getHistoryIndex();

    indexFile.write(reinterpret_cast<const uint8_t *>(&header), sizeof(header));
    indexFile.close();

    ESP_LOGI("ShotHistoryPlugin", "Created new index file");
    return true;
}

bool ShotHistoryPlugin::appendToIndex(const ShotIndexEntry &entry) {
    if (!ensureIndexExists()) {
        return false;
    }

    File indexFile = fs->open("/h/index.bin", "r+");
    if (!indexFile) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to open index file for append");
        return false;
    }

    ShotIndexHeader header{};
    if (!readIndexHeader(indexFile, header)) {
        indexFile.close();
        return false;
    }

    // Check for existing entry with same ID - update in place (upsert)
    int existingPos = findEntryPosition(indexFile, header, entry.id);
    if (existingPos >= 0) {
        if (writeEntryAtPosition(indexFile, existingPos, entry)) {
            ESP_LOGD("ShotHistoryPlugin", "Updated existing index entry for shot %u", entry.id);
            indexFile.close();
            return true;
        }
        ESP_LOGE("ShotHistoryPlugin", "Failed to update existing index entry for shot %u", entry.id);
        indexFile.close();
        return false;
    }

    // Append entry
    indexFile.seek(0, SeekEnd);
    size_t written = indexFile.write(reinterpret_cast<const uint8_t *>(&entry), sizeof(entry));
    if (written != sizeof(entry)) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to write index entry for shot %u", entry.id);
        indexFile.close();
        return false;
    }

    // Update header
    header.entryCount++;
    header.nextId = entry.id + 1;
    indexFile.seek(0, SeekSet);
    indexFile.write(reinterpret_cast<const uint8_t *>(&header), sizeof(header));

    indexFile.close();
    ESP_LOGD("ShotHistoryPlugin", "Appended shot %u to index", entry.id);
    return true;
}

template <typename Update> bool ShotHistoryPlugin::updateLiveEntries(uint32_t shotId, bool allowMissing, Update update) {
    File indexFile = fs->open("/h/index.bin", "r+");
    ShotIndexHeader header{};
    if (!indexFile || !readIndexHeader(indexFile, header))
        return false;

    // Older indexes may contain duplicates. A bad row must not prevent updating later matches.
    const size_t size = indexFile.size();
    const size_t available = size < sizeof header ? 0 : (size - sizeof header) / sizeof(ShotIndexEntry);
    bool ok = size >= sizeof header && header.entryCount <= available;
    bool found = false;
    for (uint32_t i = 0; i < header.entryCount && i < available; ++i) {
        const size_t pos = sizeof header + i * sizeof(ShotIndexEntry);
        ShotIndexEntry entry{};
        if (!readEntryAtPosition(indexFile, pos, entry)) {
            ok = false;
            continue;
        }
        if (entry.id != shotId || (entry.flags & SHOT_FLAG_DELETED))
            continue;
        found = true;
        update(entry);
        if (!writeEntryAtPosition(indexFile, pos, entry))
            ok = false;
    }
    return ok && (found || allowMissing);
}

bool ShotHistoryPlugin::saveIndexedNotes(uint32_t shotId, const JsonDocument &notes, bool markUnrated) {
    if (deleteAllInProgress || !saveNotes(*fs, shotId, notes))
        return false;
    // WebUI notes can arrive before the recorder has appended the shot to the index.
    if (pendingEntry == shotId)
        return true;
    const auto rating = notes["rating"].as<uint8_t>();
    const auto volume = notesVolume(notes);
    return updateLiveEntries(shotId, false, [rating, volume, markUnrated](ShotIndexEntry &entry) {
        entry.rating = rating;
        if (volume > 0)
            entry.volume = volume;
        if (rating > 0 || markUnrated)
            entry.flags |= SHOT_FLAG_HAS_NOTES;
    });
}

bool ShotHistoryPlugin::deleteShot(uint32_t shotId) {
    std::lock_guard<std::mutex> lock(notesMutex);
    if (deleteAllInProgress || rebuildInProgress || pendingEntry.has_value() || recording || extendedRecording || isFileOpen)
        return false;
    const String logPath = "/h/" + padId(String(shotId)) + ".slog";
    if (fs->exists(logPath) && !fs->remove(logPath))
        return false;
    // MCP looks up live rows by ID. Keep the row visible until all sidecars are gone.
    return removeShotNotes(*fs, shotId) && markIndexDeleted(shotId);
}

bool ShotHistoryPlugin::markIndexDeleted(uint32_t shotId) {
    return updateLiveEntries(shotId, true, [](ShotIndexEntry &entry) { entry.flags |= SHOT_FLAG_DELETED; });
}

bool ShotHistoryPlugin::deleteAllHistory(size_t &deleted) {
    deleted = 0;
    File directory = fs->open("/h");
    if (!directory || !directory.isDirectory()) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to open the history directory");
        return false;
    }
    // Collect first: removing entries while iterating a directory can skip files
    std::vector<String> shotFiles;
    File file = directory.openNextFile();
    while (file) {
        auto name = String(file.name());
        file.close();
        // file.name() is a bare name on some filesystems and a full path on others
        String path = name.startsWith("/") ? name : "/h/" + name;
        if (path.endsWith(".slog") || path.endsWith(".json") || path.endsWith(".json.bak") || path.endsWith(".json.tmp")) {
            shotFiles.push_back(path);
        }
        file = directory.openNextFile();
    }
    directory.close();

    // Reset the index first so a shot finishing meanwhile lands in the new one; the id counter stays monotonic
    if ((fs->exists("/h/index.bin") && !fs->remove("/h/index.bin")) || !ensureIndexExists()) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to reset the history index, nothing deleted");
        return false;
    }

    size_t failed = 0;
    for (const String &path : shotFiles) {
        if (fs->remove(path)) {
            deleted++;
        } else {
            failed++;
        }
        // Let equal-priority tasks (shot recorder, main loop) run during a long delete
        if ((deleted + failed) % 16 == 0) {
            vTaskDelay(1);
        }
    }

    if (failed > 0) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to remove %zu history files (%zu removed)", failed, deleted);
        // Re-index what is left so the surviving shots stay visible
        rebuildIndex();
        return false;
    }
    ESP_LOGI("ShotHistoryPlugin", "Deleted all shot history (%zu files)", deleted);
    return true;
}

const char *ShotHistoryPlugin::startAsyncDeleteAll() {
    std::lock_guard<std::mutex> lock(notesMutex);
    if (pendingEntry.has_value() || recording || extendedRecording || isFileOpen) {
        return "Recording in progress";
    }
    if (rebuildInProgress) {
        return "Rebuild in progress";
    }
    if (deleteAllInProgress.exchange(true)) {
        return "Delete in progress";
    }
    // Own task: unlinking hundreds of files would overrun the task watchdog on the AsyncTCP task
    BaseType_t created = xTaskCreatePinnedToCore(
        [](void *param) {
            static_cast<ShotHistoryPlugin *>(param)->runDeleteAll();
            vTaskDelete(NULL);
        },
        "ShotHistoryDelete", configMINIMAL_STACK_SIZE * 8, this, 1, NULL, 0);
    if (created != pdPASS) {
        deleteAllInProgress = false;
        return "Delete failed";
    }
    return nullptr;
}

void ShotHistoryPlugin::runDeleteAll() {
    size_t deleted = 0;
    const bool ok = deleteAllHistory(deleted);
    if (pluginManager) {
        Event doneEvent;
        doneEvent.id = "evt:history-delete-all";
        doneEvent.setString("status", ok ? "completed" : "error");
        doneEvent.setInt("deleted", static_cast<int>(deleted));
        pluginManager->trigger(doneEvent);
    }
    deleteAllInProgress = false;
}

size_t ShotHistoryPlugin::readRecentEntries(ShotIndexEntry *outEntries, size_t maxCount, size_t offset,
                                            std::optional<uint32_t> id) {
    File indexFile = fs->open("/h/index.bin", "r");
    if (!indexFile) {
        return 0;
    }

    ShotIndexHeader header{};
    if (!readIndexHeader(indexFile, header)) {
        indexFile.close();
        return 0;
    }

    if (offset >= header.entryCount || header.entryCount > (indexFile.size() - sizeof header) / sizeof(ShotIndexEntry))
        return 0;

    // Entries are appended in id order, so walking backwards yields newest first.
    size_t found = 0;
    for (uint32_t i = header.entryCount; i > 0 && found < maxCount; i--) {
        size_t entryPos = sizeof(ShotIndexHeader) + (i - 1) * sizeof(ShotIndexEntry);
        ShotIndexEntry entry{};
        if (!readEntryAtPosition(indexFile, entryPos, entry)) {
            break;
        }
        if (entry.flags & SHOT_FLAG_DELETED) {
            continue;
        }
        if (offset) {
            --offset;
            continue;
        }
        if (!id || entry.id == *id)
            outEntries[found++] = entry;
    }

    indexFile.close();
    return found;
}

void ShotHistoryPlugin::startAsyncRebuild() {
    if (deleteAllInProgress) {
        ESP_LOGW("ShotHistoryPlugin", "Delete-all in progress, ignoring rebuild request");
        // The request was already acked, so end the client's progress view
        if (pluginManager) {
            Event errorEvent;
            errorEvent.id = "evt:history-rebuild-progress";
            errorEvent.setInt("total", 0);
            errorEvent.setInt("current", 0);
            errorEvent.setString("status", "error");
            pluginManager->trigger(errorEvent);
        }
        return;
    }
    if (!rebuildInProgress) {
        rebuildInProgress = true; // Set immediately to prevent multiple rebuilds
        ESP_LOGI("ShotHistoryPlugin", "Starting immediate async rebuild task");

        // Create a dedicated task for rebuild instead of using the existing loop
        xTaskCreatePinnedToCore(
            [](void *param) {
                auto *plugin = static_cast<ShotHistoryPlugin *>(param);
                ESP_LOGI("ShotHistoryPlugin", "Rebuild task started");
                plugin->rebuildIndex();
                plugin->rebuildInProgress = false;
                ESP_LOGI("ShotHistoryPlugin", "Rebuild task completed");
                vTaskDelete(NULL); // Delete this task when done
            },
            "ShotHistoryRebuild",
            configMINIMAL_STACK_SIZE * 8, // Larger stack for file operations
            this,
            2, // Higher priority than normal
            NULL, 0);
    } else {
        ESP_LOGW("ShotHistoryPlugin", "Rebuild already in progress, ignoring request");
    }
}

void ShotHistoryPlugin::rebuildIndex() {
    ESP_LOGI("ShotHistoryPlugin", "Starting index rebuild...");

    // Send scanning event
    if (pluginManager) {
        Event startEvent;
        startEvent.id = "evt:history-rebuild-progress";
        startEvent.setInt("total", 0);
        startEvent.setInt("current", 0);
        startEvent.setString("status", "scanning");
        pluginManager->trigger(startEvent);
    }

    // Delete existing index
    fs->remove("/h/index.bin");

    // Create new empty index
    if (!ensureIndexExists()) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to create index during rebuild");
        // Emit error event
        if (pluginManager) {
            Event errorEvent;
            errorEvent.id = "evt:history-rebuild-progress";
            errorEvent.setInt("total", 0);
            errorEvent.setInt("current", 0);
            errorEvent.setString("status", "error");
            pluginManager->trigger(errorEvent);
        }
        return;
    }

    File directory = fs->open("/h");
    if (!directory || !directory.isDirectory()) {
        ESP_LOGW("ShotHistoryPlugin", "No history directory found");
        if (directory)
            directory.close();
        // Emit completion event even if no directory exists
        if (pluginManager) {
            Event completedEvent;
            completedEvent.id = "evt:history-rebuild-progress";
            completedEvent.setInt("total", 0);
            completedEvent.setInt("current", 0);
            completedEvent.setString("status", "completed");
            pluginManager->trigger(completedEvent);
        }
        return;
    }

    // Collect all .slog files
    std::vector<String> slogFiles;
    File file = directory.openNextFile();
    while (file) {
        String fname = String(file.name());
        if (fname.endsWith(".slog") && !fs_util::isHiddenPath(fname)) {
            slogFiles.push_back(fname);
        }
        file.close();
        file = directory.openNextFile();
    }
    directory.close();

    // Sort files to maintain order
    std::sort(slogFiles.begin(), slogFiles.end());

    ESP_LOGI("ShotHistoryPlugin", "Rebuilding index from %d shot files", slogFiles.size());

    // Emit start event with total file count
    if (pluginManager) {
        Event startEvent;
        startEvent.id = "evt:history-rebuild-progress";
        startEvent.setInt("total", (int)slogFiles.size());
        startEvent.setInt("current", 0);
        startEvent.setString("status", "started");
        pluginManager->trigger(startEvent);
    }

    int currentIndex = 0;
    uint32_t maxId = controller->getSettings().getHistoryIndex();
    for (const String &fileName : slogFiles) {
        currentIndex++;
        File shotFile = fs->open("/h/" + fileName, "r");
        if (!shotFile) {
            continue;
        }

        // Read shot header
        ShotLogHeader shotHeader{};
        if (shotFile.read(reinterpret_cast<uint8_t *>(&shotHeader), sizeof(shotHeader)) != sizeof(shotHeader) ||
            shotHeader.magic != SHOT_LOG_MAGIC) {
            shotFile.close();
            continue;
        }

        // Extract shot ID from filename
        int start = fileName.lastIndexOf('/') + 1;
        int end = fileName.lastIndexOf('.');
        uint32_t shotId = fileName.substring(start, end).toInt();
        if (shotId >= maxId) {
            maxId = shotId + 1;
        }

        // Create index entry
        ShotIndexEntry entry{};
        entry.id = shotId;
        entry.timestamp = shotHeader.startEpoch;
        entry.duration = shotHeader.durationMs;
        entry.volume = shotHeader.finalWeight;
        entry.rating = 0; // Will be updated if notes exist
        entry.flags = SHOT_FLAG_COMPLETED;
        strncpy(entry.profileId, shotHeader.profileId, sizeof(entry.profileId) - 1);
        entry.profileId[sizeof(entry.profileId) - 1] = '\0';
        strncpy(entry.profileName, shotHeader.profileName, sizeof(entry.profileName) - 1);
        entry.profileName[sizeof(entry.profileName) - 1] = '\0';

        // Check for incomplete shots
        if (shotHeader.sampleCount == 0) {
            entry.flags &= ~SHOT_FLAG_COMPLETED;
        }

        // Recompute the per-shot aggregates from the sample records (same math
        // as the running sums in record()).
        {
            uint32_t tempSum = 0, tempCount = 0, flowSum = 0, flowCount = 0;
            uint16_t maxPressure = 0;
            ShotLogSample sample{};
            shotFile.seek(shotHeader.headerSize, SeekSet);
            for (uint32_t s = 0; s < shotHeader.sampleCount; s++) {
                // Decode old scale ticks as well as upstream elapsed-time and
                // pumped-water records when rebuilding the existing history.
                const size_t sampleSize = shotLogSampleSize(shotHeader);
                if (sampleSize == 0) {
                    break;
                }
                uint8_t raw[sizeof(ShotLogSample)]{};
                if (shotFile.read(raw, sampleSize) != sampleSize) {
                    break;
                }
                const size_t valueOffset = shotLogHasElapsedTimestamp(shotHeader) ? 4 : 2;
                memcpy(reinterpret_cast<uint8_t *>(&sample.tt), raw + valueOffset, sampleSize - valueOffset);
                tempSum += sample.ct;
                tempCount++;
                if (sample.cp > maxPressure) {
                    maxPressure = sample.cp;
                }
                if (sample.fl > 0) {
                    flowSum += sample.fl;
                    flowCount++;
                }
            }
            entry.avgTemp = tempCount ? static_cast<uint16_t>(tempSum / tempCount) : 0;
            entry.maxPressure = maxPressure;
            entry.avgFlow = flowCount ? static_cast<uint16_t>(flowSum / flowCount) : 0;
        }

        shotFile.close();
        appendWithNotes(entry);

        // Emit progress update with adaptive frequency
        // Update every file for small rebuilds, every few files for larger ones
        int updateFrequency = slogFiles.size() <= 20 ? 1 : (slogFiles.size() <= 100 ? 3 : 5);
        if (pluginManager && (currentIndex % updateFrequency == 0 || currentIndex == slogFiles.size())) {
            Event progressEvent;
            progressEvent.id = "evt:history-rebuild-progress";
            progressEvent.setInt("total", (int)slogFiles.size());
            progressEvent.setInt("current", currentIndex);
            progressEvent.setString("status", "processing");
            pluginManager->trigger(progressEvent);
            ESP_LOGI("ShotHistoryPlugin", "Rebuild progress: %d/%d", currentIndex, (int)slogFiles.size());

            // Small delay to allow UI updates and prevent overwhelming the system
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }

    if (maxId > controller->getSettings().getHistoryIndex()) {
        controller->getSettings().setHistoryIndex(maxId);
    }

    // Emit completion event
    if (pluginManager) {
        Event completionEvent;
        completionEvent.id = "evt:history-rebuild-progress";
        completionEvent.setInt("total", (int)slogFiles.size());
        completionEvent.setInt("current", (int)slogFiles.size());
        completionEvent.setString("status", "completed");
        pluginManager->trigger(completionEvent);
    }

    ESP_LOGI("ShotHistoryPlugin", "Index rebuild completed");
}

// Index helper functions
bool ShotHistoryPlugin::readIndexHeader(File &indexFile, ShotIndexHeader &header) {
    if (indexFile.read(reinterpret_cast<uint8_t *>(&header), sizeof(header)) != sizeof(header)) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to read index header");
        return false;
    }
    if (header.magic != SHOT_INDEX_MAGIC) {
        ESP_LOGE("ShotHistoryPlugin", "Invalid index magic: 0x%08X", header.magic);
        return false;
    }
    return true;
}

int ShotHistoryPlugin::findEntryPosition(File &indexFile, const ShotIndexHeader &header, uint32_t shotId) {
    for (uint32_t i = 0; i < header.entryCount; i++) {
        size_t entryPos = sizeof(ShotIndexHeader) + i * sizeof(ShotIndexEntry);
        indexFile.seek(entryPos, SeekSet);

        ShotIndexEntry entry{};
        if (!readEntryAtPosition(indexFile, entryPos, entry)) {
            ESP_LOGW("ShotHistoryPlugin", "Failed to read entry at position %u", i);
            break;
        }

        if (entry.id == shotId) {
            return entryPos;
        }
    }
    return -1;
}
