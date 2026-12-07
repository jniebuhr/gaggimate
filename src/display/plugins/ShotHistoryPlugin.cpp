#include "ShotHistoryPlugin.h"

#include <LittleFS.h>
#include <SD_MMC.h>
#include <cmath>
#include <display/core/Controller.h>
#include <display/core/GrindDose.h>
#include <display/core/ProfileManager.h>
#include <display/core/process/BrewProcess.h>
#include <display/core/utils.h>
#include <display/models/shot_log_format.h>
#include <display/util/FsUtil.h>
#include <display/util/PsramAllocator.h>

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
                isFileOpen = true;
                // Prepare header
                memset(&header, 0, sizeof(header));
                header.magic = SHOT_LOG_MAGIC;
                header.version = SHOT_LOG_VERSION;
                header.reserved0 = (uint8_t)SHOT_LOG_SAMPLE_SIZE; // record sample size actually used
                header.headerSize = SHOT_LOG_HEADER_SIZE;
                header.sampleInterval = SHOT_LOG_SAMPLE_INTERVAL_MS;
                header.fieldsMask = SHOT_LOG_FIELDS_MASK_ALL;
                header.startEpoch = getTime();
                Profile profile = controller->getProfileManager()->getSelectedProfile();
                strncpy(header.profileId, profile.id.c_str(), sizeof(header.profileId) - 1);
                header.profileId[sizeof(header.profileId) - 1] = '\0';
                strncpy(header.profileName, profile.label.c_str(), sizeof(header.profileName) - 1);
                header.profileName[sizeof(header.profileName) - 1] = '\0';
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
                    recordPhaseTransition(currentPhase, sampleCount, static_cast<uint8_t>(brewProcess->lastExitReason));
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
        isFileOpen = false;
        pluginManager->trigger("history:shot:recorded"); // final weight and pumped water are written
        unsigned long duration = header.durationMs;
        // The shot's grind dose is used only if this shot is kept and the dose is still the peeked one
        const float peekedGrindDose = shotGrindDose;
        const uint16_t peekedGrindGeneration = shotGrindGeneration;
        shotGrindDose = 0.0f;
        if (duration <= 7500) { // Exclude failed shots and flushes (a discarded shot does not consume the grind dose)
            fs->remove("/h/" + currentId + ".slog");
        } else {
            const float grindDose =
                (peekedGrindDose > 0.0f && controller->consumePendingGrindDose(peekedGrindGeneration)) ? peekedGrindDose : 0.0f;
            controller->getSettings().setHistoryIndex(controller->getSettings().getHistoryIndex() + 1);
            cleanupHistory();

            // Merge so notes saved during extended recording keep a user-entered dose
            const float noteDose = shotNoteDose(grindDose, shotDose);
            if (noteDose > 0.0f) {
                JsonDocument notes(&psramAllocator);
                loadNotes(currentId, notes);
                if (notes["doseIn"].isNull() || notes["doseIn"].as<String>().isEmpty()) {
                    notes["doseIn"] = String(noteDose, 1);
                    notes["doseInSource"] = shotNoteDoseSource(grindDose, shotDose); // non-null: noteDose > 0
                    saveNotes(currentId, notes);
                }
            }

            // Always create a complete index entry via upsert.
            // If an early entry exists, it gets overwritten with final data.
            // If no early entry exists, a new one is appended.
            ShotIndexEntry indexEntry{};
            indexEntry.id = currentId.toInt();
            indexEntry.timestamp = header.startEpoch;
            indexEntry.duration = header.durationMs;
            indexEntry.volume = header.finalWeight;
            indexEntry.rating = 0;
            indexEntry.flags = SHOT_FLAG_COMPLETED | (fs->exists(resolveNotesPath(currentId.toInt())) ? SHOT_FLAG_HAS_NOTES : 0);
            strncpy(indexEntry.profileId, header.profileId, sizeof(indexEntry.profileId) - 1);
            indexEntry.profileId[sizeof(indexEntry.profileId) - 1] = '\0';
            strncpy(indexEntry.profileName, header.profileName, sizeof(indexEntry.profileName) - 1);
            indexEntry.profileName[sizeof(indexEntry.profileName) - 1] = '\0';
            indexEntry.avgTemp = tempSampleCount ? static_cast<uint16_t>(tempSumScaled / tempSampleCount) : 0;
            indexEntry.maxPressure = maxPressureScaled;
            indexEntry.avgFlow = positiveFlowCount ? static_cast<uint16_t>(flowSumScaled / positiveFlowCount) : 0;

            if (!appendToIndex(indexEntry)) {
                ESP_LOGE("ShotHistoryPlugin", "CRITICAL: Failed to add completed shot %u to index", indexEntry.id);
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
                pluginManager->trigger(savedEvent);
            }
        }
    }
}

void ShotHistoryPlugin::startRecording() {
    {
        // Deref under the process lock — other tasks delete the process at any time (GM-147).
        std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
        Process *process = controller->getProcess();
        if (process != nullptr && process->getType() == MODE_BREW) {
            BrewProcess *brewProcess = static_cast<BrewProcess *>(process);
            if (brewProcess->isUtility()) {
                return;
            }
            // Capture initial volumetric mode state (brew by weight vs brew by time)
            shotStartedVolumetric = brewProcess->target == ProcessTarget::VOLUMETRIC;
            // Capture the brew delay the shot runs with (fixed at process construction)
            currentBrewDelay = brewProcess->brewDelay;
        }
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
    currentProfileName = controller->getProfileManager()->getSelectedProfile().label;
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

    // Peek (never consume) the dose of the last grind; the shot consumes it only when it is kept (see loop)
    const auto grindDose = controller->peekPendingGrindDose();
    pendingShotGrindDose = grindDose.grams;
    pendingShotGrindGeneration = grindDose.generation;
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

    // Hand the peeked grind dose over to the shot being saved. Only a recorded (non-utility) shot has one; an older
    // unsaved value is kept when this shot saw none. shotGrindDose is cleared when its shot is saved or discarded.
    if (recording && pendingShotGrindDose > 0.0f) {
        shotGrindDose = pendingShotGrindDose;
        shotGrindGeneration = pendingShotGrindGeneration;
    }
    pendingShotGrindDose = 0.0f;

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

void ShotHistoryPlugin::recordPhaseTransition(uint8_t phaseNumber, uint16_t sampleIndex, uint8_t reason) {
    // Only record if we have space and a valid header
    if (header.phaseTransitionCount >= 12 || !isFileOpen) {
        return;
    }

    // Get current profile to extract phase name
    Profile profile = controller->getProfileManager()->getSelectedProfile();
    PhaseTransition &transition = header.phaseTransitions[header.phaseTransitionCount];

    transition.sampleIndex = sampleIndex;
    transition.phaseNumber = phaseNumber;
    transition.transitionReason = reason; // PhaseExitReason for why the previous phase ended

    // Get phase name from profile
    if (phaseNumber < profile.phases.size()) {
        strncpy(transition.phaseName, profile.phases[phaseNumber].name.c_str(), sizeof(transition.phaseName) - 1);
        transition.phaseName[sizeof(transition.phaseName) - 1] = '\0';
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
        if (end > start) {
            uint32_t shotId = fname.substring(start, end).toInt();
            markIndexDeleted(shotId);
            fs->remove(notesPath(shotId));
            fs->remove(legacyNotesPath(shotId));
        }

        fs->remove(fname);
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
        auto id = request["id"].as<String>();
        String paddedId = id;
        while (paddedId.length() < 6) {
            paddedId = "0" + paddedId;
        }
        // A log that is already gone still clears its index entry, or the shot could never be removed
        const String slogPath = "/h/" + paddedId + ".slog";
        if (fs->exists(slogPath) && !fs->remove(slogPath)) {
            response["error"] = "Delete failed";
        } else {
            fs->remove(notesPath(id.toInt()));
            fs->remove(legacyNotesPath(id.toInt()));

            // Mark as deleted in index
            markIndexDeleted(id.toInt());

            response["msg"] = "Ok";
        }
    } else if (type == "req:history:delete-all") {
        if (const char *error = startAsyncDeleteAll()) {
            response["error"] = error;
        } else {
            response["msg"] = "Delete started";
        }
    } else if (type == "req:history:notes:get") {
        auto id = request["id"].as<String>();
        JsonDocument notes(&psramAllocator);
        loadNotes(id, notes);
        response["notes"] = notes;
    } else if (type == "req:history:notes:save") {
        auto id = request["id"].as<String>();
        JsonDocument notes; // explicit document: variant->const JsonDocument& is ambiguous on clang
        notes.set(request["notes"]);
        // The web UI echoes doseInSource back; other clients may omit it or send a bad value. resolveDoseInSource
        // marks a changed dose "manual" and otherwise keeps a valid incoming or stored source.
        JsonDocument stored(&psramAllocator);
        loadNotes(id, stored);
        const auto text = [](JsonVariantConst value) { return value.is<const char *>() ? value.as<const char *>() : nullptr; };
        const char *source = resolveDoseInSource(text(stored["doseIn"]), text(stored["doseInSource"]), text(notes["doseIn"]),
                                                 text(notes["doseInSource"]));
        if (source != nullptr) {
            notes["doseInSource"] = source;
        } else {
            notes.remove("doseInSource");
        }
        saveNotes(id, notes);

        // Update rating and volume in index
        uint8_t rating = notes["rating"].as<uint8_t>();

        // Check if user provided a doseOut value to override volume
        uint16_t volume = 0;
        if (notes["doseOut"].is<String>() && !notes["doseOut"].as<String>().isEmpty()) {
            float doseOut = notes["doseOut"].as<String>().toFloat();
            if (doseOut > 0.0f) {
                volume = encodeUnsigned(doseOut, WEIGHT_SCALE, WEIGHT_MAX_VALUE);
            }
        }

        // Always use updateIndexMetadata - it handles both rating and optional volume
        updateIndexMetadata(id.toInt(), rating, volume);

        response["msg"] = "Ok";
    } else if (type == "req:history:rebuild") {
        // Rebuild is now handled asynchronously by WebUIPlugin
        // This path shouldn't be reached, but handle it just in case
        response["msg"] = "Use async rebuild";
    }
}

void ShotHistoryPlugin::saveNotes(const String &id, const JsonDocument &notes) {
    File file = fs->open(resolveNotesPath(id.toInt()), FILE_WRITE);
    if (file) {
        String notesStr;
        serializeJson(notes, notesStr);
        file.print(notesStr);
        file.close();
    }
}

void ShotHistoryPlugin::loadNotes(const String &id, JsonDocument &notes) {
    File file = fs->open(resolveNotesPath(id.toInt()), "r");
    if (file) {
        String notesStr = file.readString();
        file.close();
        deserializeJson(notes, notesStr);
    }
}

// Returns the canonical notes path, moving a legacy unpadded-id file onto it (the UI has shown that one since #449)
String ShotHistoryPlugin::resolveNotesPath(uint32_t id) {
    String path = notesPath(id);
    String legacy = legacyNotesPath(id);
    if (legacy != path && fs->exists(legacy)) {
        fs->remove(path);
        if (!fs->rename(legacy.c_str(), path.c_str())) {
            return legacy;
        }
    }
    return path;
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

void ShotHistoryPlugin::updateIndexMetadata(uint32_t shotId, uint8_t rating, uint16_t volume) {
    File indexFile = fs->open("/h/index.bin", "r+");
    if (!indexFile) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to open index file for metadata update");
        return;
    }

    ShotIndexHeader header{};
    if (!readIndexHeader(indexFile, header)) {
        indexFile.close();
        return;
    }

    int entryPos = findEntryPosition(indexFile, header, shotId);
    if (entryPos >= 0) {
        ShotIndexEntry entry{};
        if (readEntryAtPosition(indexFile, entryPos, entry)) {
            entry.rating = rating;
            if (volume > 0) {
                entry.volume = volume;
            }
            if (rating > 0) {
                entry.flags |= SHOT_FLAG_HAS_NOTES;
            }

            if (writeEntryAtPosition(indexFile, entryPos, entry)) {
                ESP_LOGD("ShotHistoryPlugin", "Updated metadata for shot %u: rating=%u, volume=%u", shotId, rating, volume);
            }
        }
    } else {
        ESP_LOGW("ShotHistoryPlugin", "Shot %u not found in index for metadata update", shotId);
    }

    indexFile.close();
}

void ShotHistoryPlugin::markIndexDeleted(uint32_t shotId) {
    File indexFile = fs->open("/h/index.bin", "r+");
    if (!indexFile) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to open index file for deletion marking");
        return;
    }

    ShotIndexHeader header{};
    if (!readIndexHeader(indexFile, header)) {
        indexFile.close();
        return;
    }

    // Find ALL entries with this shot ID and mark them as deleted
    uint32_t duplicatesFound = 0;

    for (uint32_t i = 0; i < header.entryCount; i++) {
        size_t entryPos = sizeof(ShotIndexHeader) + i * sizeof(ShotIndexEntry);
        ShotIndexEntry entry{};
        if (readEntryAtPosition(indexFile, entryPos, entry)) {
            if (entry.id == shotId) {
                duplicatesFound++;

                // Mark this entry as deleted
                entry.flags |= SHOT_FLAG_DELETED;

                if (writeEntryAtPosition(indexFile, entryPos, entry)) {
                    ESP_LOGD("ShotHistoryPlugin", "Marked shot %u as deleted in index (duplicate #%u)", shotId, duplicatesFound);
                }
            }
        }
    }

    if (duplicatesFound == 0) {
        ESP_LOGW("ShotHistoryPlugin", "Shot %u not found in index for deletion marking", shotId);
    } else if (duplicatesFound > 1) {
        ESP_LOGW("ShotHistoryPlugin", "Found and marked %u duplicate entries for shot %u as deleted", duplicatesFound, shotId);
    }

    indexFile.close();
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
        if (path.endsWith(".slog") || path.endsWith(".json")) {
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
    if (recording || extendedRecording || isFileOpen) {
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

size_t ShotHistoryPlugin::readRecentEntries(ShotIndexEntry *outEntries, size_t maxCount) {
    File indexFile = fs->open("/h/index.bin", "r");
    if (!indexFile) {
        return 0;
    }

    ShotIndexHeader header{};
    if (!readIndexHeader(indexFile, header)) {
        indexFile.close();
        return 0;
    }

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

        // Check for notes and extract rating and volume override
        String shotNotesPath = resolveNotesPath(shotId);
        if (fs->exists(shotNotesPath)) {
            entry.flags |= SHOT_FLAG_HAS_NOTES;

            File notesFile = fs->open(shotNotesPath, "r");
            if (notesFile) {
                String notesStr = notesFile.readString();
                notesFile.close();

                JsonDocument notesDoc(&psramAllocator);
                if (deserializeJson(notesDoc, notesStr) == DeserializationError::Ok) {
                    entry.rating = notesDoc["rating"].as<uint8_t>();

                    // Check if user provided a doseOut value to override volume
                    if (notesDoc["doseOut"].is<String>() && !notesDoc["doseOut"].as<String>().isEmpty()) {
                        float doseOut = notesDoc["doseOut"].as<String>().toFloat();
                        if (doseOut > 0.0f) {
                            entry.volume = encodeUnsigned(doseOut, WEIGHT_SCALE, WEIGHT_MAX_VALUE);
                        }
                    }
                }
            }
        }

        shotFile.close();

        // Append to index
        appendToIndex(entry);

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

bool ShotHistoryPlugin::readEntryAtPosition(File &indexFile, size_t position, ShotIndexEntry &entry) {
    indexFile.seek(position, SeekSet);
    if (indexFile.read(reinterpret_cast<uint8_t *>(&entry), sizeof(entry)) != sizeof(entry)) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to read entry at position %zu", position);
        return false;
    }
    return true;
}

bool ShotHistoryPlugin::writeEntryAtPosition(File &indexFile, size_t position, const ShotIndexEntry &entry) {
    indexFile.seek(position, SeekSet);
    if (indexFile.write(reinterpret_cast<const uint8_t *>(&entry), sizeof(entry)) != sizeof(entry)) {
        ESP_LOGE("ShotHistoryPlugin", "Failed to write entry at position %zu", position);
        return false;
    }
    return true;
}
