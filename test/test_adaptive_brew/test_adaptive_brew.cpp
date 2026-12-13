#include <unity.h>
unsigned long millis();
#define ESP_LOGW(tag, fmt, ...) ((void)0)
#include <ArduinoJson.h>
#include <display/core/process/AdaptivePumpGuard.h>
#include <display/core/process/BrewProcess.h>
#include <fstream>
#include <sstream>

static unsigned long fakeNow = 1000;
unsigned long millis() { return fakeNow; }
static const char *examples[] = {"docs/adaptive-brew/adaptive-bloom-flow.json", "docs/adaptive-brew/adaptive-bloom-gravity.json"};

static bool readProfile(const char *path, JsonDocument &doc, Profile &profile) {
    std::ifstream file(path);
    if (!file)
        return false;
    std::ostringstream text;
    text << file.rdbuf();
    const std::string json = text.str();
    if (deserializeJson(doc, json.c_str()))
        return false;
    return parseProfile(doc.as<JsonObject>(), profile);
}

static void test_example_profiles_parse_write_and_reparse() {
    for (const char *path : examples) {
        JsonDocument input;
        Profile profile;
        TEST_ASSERT_TRUE_MESSAGE(readProfile(path, input, profile), path);
        TEST_ASSERT_TRUE(profile.adaptive.enabled);
        TEST_ASSERT_TRUE(profile.adaptive.pausePumpedMl > 0);
        TEST_ASSERT_TRUE(profile.adaptive.maxShotSeconds > 0);
        JsonDocument written;
        JsonObject writtenObject = written.to<JsonObject>();
        writeProfile(writtenObject, profile);
        std::string serialized;
        serializeJson(written, serialized);
        JsonDocument reparsed;
        TEST_ASSERT_FALSE(deserializeJson(reparsed, serialized.c_str()));
        Profile roundTrip;
        TEST_ASSERT_TRUE(parseProfile(reparsed.as<JsonObject>(), roundTrip));
        TEST_ASSERT_EQUAL_FLOAT(profile.adaptive.pausePumpedMl, roundTrip.adaptive.pausePumpedMl);
        TEST_ASSERT_EQUAL_UINT16(profile.adaptive.maxShotSeconds, roundTrip.adaptive.maxShotSeconds);
        TEST_ASSERT_EQUAL_UINT(profile.phases.size(), roundTrip.phases.size());
    }
}

static void test_explicit_zero_caps_reject_and_legacy_profile_stays_disabled() {
    JsonDocument source;
    Profile valid;
    TEST_ASSERT_TRUE(readProfile(examples[0], source, valid));
    source["adaptive"]["pausePumpedMl"] = 0;
    Profile rejected;
    TEST_ASSERT_FALSE(parseProfile(source.as<JsonObject>(), rejected));
    JsonDocument unsupported;
    Profile parsedExample;
    TEST_ASSERT_TRUE(readProfile(examples[0], unsupported, parsedExample));
    unsupported["phases"][0]["pump"] = 50;
    TEST_ASSERT_FALSE(parseProfile(unsupported.as<JsonObject>(), rejected));

    JsonDocument legacy;
    Profile legacyProfile;
    TEST_ASSERT_TRUE(readProfile(examples[0], legacy, legacyProfile));
    legacy.remove("adaptive");
    for (JsonObject phase : legacy["phases"].as<JsonArray>())
        phase.remove("adaptive");
    Profile parsedLegacy;
    TEST_ASSERT_TRUE(parseProfile(legacy.as<JsonObject>(), parsedLegacy));
    TEST_ASSERT_FALSE(parsedLegacy.adaptive.enabled);
    JsonDocument savedLegacy;
    JsonObject legacyObject = savedLegacy.to<JsonObject>();
    writeProfile(legacyObject, parsedLegacy);
    TEST_ASSERT_FALSE(savedLegacy["adaptive"].is<JsonObject>());
}

static void test_both_example_replays_cover_early_no_drip_stale_and_signed_feedback() {
    for (const char *path : examples) {
        JsonDocument doc;
        Profile profile;
        TEST_ASSERT_TRUE(readProfile(path, doc, profile));
        fakeNow = 1000;
        BrewProcess process(profile, ProcessTarget::VOLUMETRIC);
        TEST_ASSERT_TRUE(process.isAdaptivePumpPaused()); // no initial physical scale sample: fail closed
        TEST_ASSERT_EQUAL_FLOAT(0.0f, process.getPumpFlow());
        process.updateScaleSample(fakeNow, 100.0f); // scale baseline before drops
        fakeNow = 1500;
        process.updateWaterPumped(2.0f);
        process.updateScaleSample(fakeNow, 100.0f);
        fakeNow = 2000;
        process.updateWaterPumped(4.0f);
        process.updateScaleSample(fakeNow, 100.0f);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, process.adaptiveFlowCorrection);
        fakeNow = 3501; // stale/disconnected after the last real sample
        TEST_ASSERT_TRUE(process.isAdaptivePumpPaused());
        TEST_ASSERT_EQUAL_FLOAT(0.0f, process.getPumpFlow());
        fakeNow = 4000;
        process.updateScaleSample(fakeNow, 100.0f); // recovery starts at zero
        TEST_ASSERT_EQUAL_FLOAT(0.0f, process.getPumpFlow());
        fakeNow = 5000;
        process.updateScaleSample(fakeNow, 100.5f); // first drops: positive error
        TEST_ASSERT_TRUE(process.getPumpFlow() <= profile.adaptive.correctionSlewPerSecond + 0.01f);
        TEST_ASSERT_TRUE(profile.adaptive.drainLimited ? process.adaptiveFlowCorrection == 0
                                                       : process.adaptiveFlowCorrection > 0);
        TEST_ASSERT_TRUE(process.getPumpFlow() <= process.currentPhase.pumpAdvanced.flow + profile.adaptive.maxFlowCorrection);
        fakeNow = 6000;
        process.updateScaleSample(fakeNow, 108.5f);
        fakeNow = 7000;
        process.updateScaleSample(fakeNow, 116.5f); // rapid outflow: negative correction
        TEST_ASSERT_TRUE(profile.adaptive.drainLimited ? process.adaptiveFlowCorrection == 0
                                                       : process.adaptiveFlowCorrection < 0);

        process.updateWaterPumped(profile.adaptive.pausePumpedMl + process.relativeScaleGain + 1.0f);
        TEST_ASSERT_EQUAL(PhaseExitReason::SAFETY, process.currentPhaseExitReason());

        fakeNow = 1000;
        BrewProcess timeCapped(profile, ProcessTarget::TIME);
        fakeNow += static_cast<unsigned long>(profile.adaptive.maxShotSeconds) * 1000UL;
        TEST_ASSERT_EQUAL(PhaseExitReason::SAFETY, timeCapped.currentPhaseExitReason());
    }
}

static void test_gravity_drawdown_exits_on_measured_pressure_and_low_outflow() {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(examples[1], doc, profile));
    Phase drawdown = profile.phases.back();
    profile.phases.clear();
    profile.phases.push_back(drawdown);
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::TIME);
    process.updatePressure(0.3f);
    process.updateScaleSample(fakeNow, 100.0f);
    fakeNow = 1500;
    process.updateScaleSample(fakeNow, 101.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, process.getPumpFlow());
    PhaseExitReason reason = PhaseExitReason::NONE;
    for (fakeNow = 2000; fakeNow <= 15000 && reason == PhaseExitReason::NONE; fakeNow += 500) {
        process.updateScaleSample(fakeNow, 101.0f); // continue observing drips with pump at zero
        reason = process.currentPhaseExitReason();
    }
    TEST_ASSERT_EQUAL(PhaseExitReason::TARGET_FLOW, reason);
}

static void test_adaptive_pump_dispatch_fails_closed() {
    TEST_ASSERT_TRUE(shouldInhibitAdaptivePump(true, false, true, false, 2.0f));   // missing pressure/flow capability
    TEST_ASSERT_TRUE(shouldInhibitAdaptivePump(true, true, false, false, 2.0f));   // unsupported simple/pressure phase
    TEST_ASSERT_TRUE(shouldInhibitAdaptivePump(true, true, true, true, 2.0f));     // stale or retention pause
    TEST_ASSERT_TRUE(shouldInhibitAdaptivePump(true, true, true, false, 0.0f));    // explicit zero-flow phase
    TEST_ASSERT_TRUE(shouldInhibitAdaptivePump(true, true, true, false, NAN));     // invalid demand
    TEST_ASSERT_FALSE(shouldInhibitAdaptivePump(false, false, false, true, 2.0f)); // legacy behavior unchanged
    TEST_ASSERT_FALSE(shouldInhibitAdaptivePump(true, true, true, false, 1.0f));   // supported live flow
}

static void test_example_replays_reach_drawdown_before_shot_cap() {
    for (const char *path : examples) {
        JsonDocument doc;
        Profile profile;
        TEST_ASSERT_TRUE(readProfile(path, doc, profile));
        fakeNow = 1000;
        BrewProcess process(profile, ProcessTarget::TIME);
        process.updateScaleSample(fakeNow, 100.0f);
        float pumped = 0.0f;
        bool reachedDrawdown = false;
        unsigned long drawdownStartedAt = 0;
        unsigned long finishedAt = 0;
        const unsigned long limit = static_cast<unsigned long>(profile.adaptive.maxShotSeconds + 1) * 1000UL;
        for (unsigned long elapsed = 500; elapsed <= limit && process.isActive(); elapsed += 500) {
            fakeNow = 1000 + elapsed;
            process.updateScaleSample(fakeNow, 100.0f); // early low-flow period, then continuing live samples
            pumped += 0.5f * process.getPumpFlow();
            process.updateWaterPumped(pumped);
            process.progress();
            if (!reachedDrawdown && process.phaseIndex + 1 == profile.phases.size()) {
                reachedDrawdown = true;
                drawdownStartedAt = elapsed;
            }
            if (!process.isActive())
                finishedAt = elapsed;
        }
        if (profile.phases.size() == 5) {
            TEST_ASSERT_TRUE(reachedDrawdown);
            TEST_ASSERT_EQUAL_UINT32(128000, drawdownStartedAt); // 8s + 20s + 10s + 90s
            TEST_ASSERT_FLOAT_WITHIN(0.5f, 16.0f, pumped);       // No drainage: the retention guard must stop the pump.
        }
        TEST_ASSERT_FALSE(process.isActive());
        const unsigned long expectedFinish = profile.phases.size() == 5
                                                 ? 173000UL // 8+20+10+90+45 seconds, before the 180 s cap
                                                 : static_cast<unsigned long>(profile.adaptive.maxShotSeconds) * 1000UL;
        TEST_ASSERT_EQUAL_UINT32(expectedFinish, finishedAt);
        TEST_ASSERT_TRUE(pumped < profile.adaptive.pausePumpedMl);
    }
}

static void test_shot_wide_retention_guard_hysteresis_pauses_and_resumes() {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(examples[0], doc, profile));
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::TIME);
    process.updateScaleSample(fakeNow, 100.0f);
    process.updateWaterPumped(50.0f);
    TEST_ASSERT_TRUE(process.isAdaptivePumpPaused()); // 50 ml estimate > 45 ml pause threshold
    TEST_ASSERT_EQUAL_FLOAT(0.0f, process.getPumpFlow());
    fakeNow = 1500;
    process.updateScaleSample(fakeNow, 105.0f);
    TEST_ASSERT_EQUAL_FLOAT(45.0f, process.getEstimatedRetention());
    TEST_ASSERT_TRUE(process.isAdaptivePumpPaused()); // hysteresis holds above the 35 ml resume threshold
    fakeNow = 2000;
    process.updateScaleSample(fakeNow, 110.0f);
    TEST_ASSERT_EQUAL_FLOAT(40.0f, process.getEstimatedRetention());
    TEST_ASSERT_TRUE(process.isAdaptivePumpPaused());
    fakeNow = 2500;
    process.updateScaleSample(fakeNow, 115.0f);
    TEST_ASSERT_EQUAL_FLOAT(35.0f, process.getEstimatedRetention());
    TEST_ASSERT_FALSE(process.isAdaptivePumpPaused());
    TEST_ASSERT_TRUE(process.getPumpFlow() > 0.0f);
}

static void test_retention_estimate_survives_phase_boundary() {
    Profile profile;
    profile.adaptive.enabled = true;
    profile.adaptive.staleSampleMs = 1500;
    profile.adaptive.pausePumpedMl = 120.0f;
    profile.adaptive.maxShotSeconds = 45;
    Phase first{};
    first.duration = 0.5f;
    Phase second{};
    second.duration = 10.0f;
    profile.phases.push_back(first);
    profile.phases.push_back(second);
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::TIME);
    process.updateWaterPumped(4.0f);
    process.updateScaleSample(fakeNow, 100.0f);
    fakeNow = 1501;
    process.updateScaleSample(fakeNow, 102.0f);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, process.getEstimatedRetention());
    process.progress();
    TEST_ASSERT_EQUAL_UINT(1, process.phaseIndex);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, process.getEstimatedRetention());
}

static void test_live_tail_prediction_replaces_legacy_model_delay() {
    auto make = [](bool adaptive, float target) {
        Profile profile;
        profile.adaptive.enabled = adaptive;
        profile.adaptive.staleSampleMs = 1500;
        profile.adaptive.tailSeconds = adaptive ? 1.5f : 0.0f;
        profile.adaptive.pausePumpedMl = adaptive ? 120.0f : 0.0f;
        profile.adaptive.maxShotSeconds = adaptive ? 45 : 0;
        Phase phase{};
        phase.duration = 60;
        phase.pumpIsSimple = false;
        phase.pumpAdvanced.target = PumpTarget::PUMP_TARGET_FLOW;
        phase.pumpAdvanced.flow = 3.0f;
        phase.transition.duration = 0;
        phase.targets.push_back({TargetType::TARGET_TYPE_VOLUMETRIC, TargetOperator::GTE, target});
        profile.phases.push_back(phase);
        return profile;
    };
    fakeNow = 1000;
    auto legacyProfile = make(false, 81.0f);
    BrewProcess legacy(legacyProfile, ProcessTarget::VOLUMETRIC, 1000);
    legacy.updateVolume(78.5);
    fakeNow = 2000;
    legacy.updateVolume(79.5); // modeled rate is 1 ml/s; legacy delay adds 1 ml
    TEST_ASSERT_EQUAL(PhaseExitReason::NONE, legacy.currentPhaseExitReason());

    fakeNow = 1000;
    auto adaptiveProfile = make(true, 80.0f);
    BrewProcess adaptive(adaptiveProfile, ProcessTarget::VOLUMETRIC, 1000);
    adaptive.updateScaleSample(fakeNow, 0.0f);
    fakeNow = 2000;
    adaptive.updateScaleSample(fakeNow, 8.57f); // smoothed actual outflow ~= 3 g/s
    adaptive.updateVolume(78.5);
    fakeNow = 3000;
    adaptive.updateVolume(79.5);
    TEST_ASSERT_EQUAL(PhaseExitReason::TARGET_VOLUMETRIC, adaptive.currentPhaseExitReason());

    fakeNow = 1000;
    auto noDoubleProfile = make(true, 84.5f);
    BrewProcess noDouble(noDoubleProfile, ProcessTarget::VOLUMETRIC, 1000);
    noDouble.updateScaleSample(fakeNow, 0.0f);
    fakeNow = 2000;
    noDouble.updateScaleSample(fakeNow, 8.57f);
    noDouble.updateVolume(78.5);
    fakeNow = 3000;
    noDouble.updateVolume(79.5);
    TEST_ASSERT_EQUAL(PhaseExitReason::NONE, noDouble.currentPhaseExitReason()); // 4.5 ml tail, not tail + model 1 ml
}

struct RapidReplay {
    PhaseExitReason exitReason = PhaseExitReason::NONE;
    PhaseExitReason prewetExit = PhaseExitReason::NONE;
    PhaseExitReason rapidExit = PhaseExitReason::NONE;
    float cupWeight = 0.0f;
    float outflow = 0.0f;
    float prewetWeight = 0.0f;
    float rapidHandoffWeight = 0.0f;
    float pumpedMl = 0.0f;
    unsigned long stopAt = 0;
    unsigned long prewetPhaseMs = 0;
    unsigned long rapidPhaseMs = 0;
    unsigned long finishPhaseMs = 0;
};

static RapidReplay replay_rapid_example(bool tailPrediction, unsigned long maxElapsed = 35000) {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(examples[0], doc, profile));
    TEST_ASSERT_EQUAL_FLOAT(16.0f, profile.dose);
    TEST_ASSERT_EQUAL_FLOAT(6.0f, profile.phases[0].getVolumetricTarget().value);
    TEST_ASSERT_EQUAL_FLOAT(62.0f, profile.phases[1].getVolumetricTarget().value);
    TEST_ASSERT_EQUAL_FLOAT(80.0f, profile.phases.back().getVolumetricTarget().value);
    if (!tailPrediction)
        profile.adaptive.tailSeconds = 0.0f;

    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::VOLUMETRIC, 0.0);
    float weight = 0.0f;
    RapidReplay replay;
    process.updateScaleSample(fakeNow, weight);
    for (unsigned long elapsed = 500; elapsed <= maxElapsed && process.isActive(); elapsed += 500) {
        fakeNow = 1000 + elapsed;
        float rate = 0.0f; // no drops initially, then prewet and nominal extraction outflow
        if (elapsed > 2000 && elapsed <= 6000)
            rate = 1.5f;
        else if (elapsed > 6000)
            rate = 3.5f;
        weight += rate * 0.5f;
        process.updateScaleSample(fakeNow, weight);
        process.updateVolume(weight);
        process.updateWaterPumped(process.waterPumped + process.getPumpFlow() * 0.5f);
        const unsigned int oldPhase = process.phaseIndex;
        const unsigned long oldPhaseStarted = process.currentPhaseStarted;
        process.progress();
        if (process.phaseIndex > oldPhase) {
            const unsigned long phaseTime = fakeNow - oldPhaseStarted;
            if (oldPhase == 0) {
                replay.prewetExit = process.lastExitReason;
                replay.prewetPhaseMs = phaseTime;
                replay.prewetWeight = weight;
            } else if (oldPhase == 1) {
                replay.rapidExit = process.lastExitReason;
                replay.rapidPhaseMs = phaseTime;
                replay.rapidHandoffWeight = weight;
            }
        }
        if (!process.isActive()) {
            replay.exitReason = process.lastExitReason;
            replay.cupWeight = weight;
            replay.outflow = process.smoothedOutflow;
            replay.pumpedMl = process.waterPumped;
            replay.stopAt = elapsed;
            replay.finishPhaseMs = fakeNow - process.currentPhaseStarted;
        }
    }
    if (process.isActive()) {
        replay.exitReason = process.currentPhaseExitReason();
        replay.cupWeight = weight;
        replay.outflow = process.smoothedOutflow;
        replay.pumpedMl = process.waterPumped;
        replay.stopAt = maxElapsed;
        replay.finishPhaseMs = fakeNow - process.currentPhaseStarted;
    }
    return replay;
}

static void test_real_rapid_profile_stops_on_predicted_80g_before_caps() {
    RapidReplay predicted = replay_rapid_example(true);
    TEST_ASSERT_EQUAL(PhaseExitReason::TARGET_VOLUMETRIC, predicted.prewetExit);
    TEST_ASSERT_EQUAL(PhaseExitReason::TARGET_VOLUMETRIC, predicted.rapidExit);
    TEST_ASSERT_EQUAL(PhaseExitReason::TARGET_VOLUMETRIC, predicted.exitReason);
    TEST_ASSERT_EQUAL_UINT32(6000, predicted.prewetPhaseMs);
    TEST_ASSERT_EQUAL_UINT32(16000, predicted.rapidPhaseMs);
    TEST_ASSERT_EQUAL_FLOAT(6.0f, predicted.prewetWeight);
    TEST_ASSERT_EQUAL_FLOAT(62.0f, predicted.rapidHandoffWeight);
    TEST_ASSERT_EQUAL_UINT32(26000, predicted.stopAt);
    TEST_ASSERT_EQUAL_UINT32(4000, predicted.finishPhaseMs);
    TEST_ASSERT_EQUAL_FLOAT(76.0f, predicted.cupWeight);
    TEST_ASSERT_TRUE(predicted.cupWeight < 80.0f);
    TEST_ASSERT_TRUE(predicted.outflow > 3.4f && predicted.outflow < 3.6f);
    TEST_ASSERT_TRUE(predicted.cupWeight + predicted.outflow * 1.5f >= 80.0f);
    TEST_ASSERT_TRUE(predicted.stopAt < 35000UL); // before finish fallback and shot cap
    TEST_ASSERT_TRUE(predicted.finishPhaseMs >= 3500UL && predicted.finishPhaseMs < 8000UL);
    TEST_ASSERT_TRUE(predicted.pumpedMl < 150.0f);

    RapidReplay actualOnly = replay_rapid_example(false, 30000);
    TEST_ASSERT_EQUAL(PhaseExitReason::TARGET_VOLUMETRIC, actualOnly.prewetExit);
    TEST_ASSERT_EQUAL(PhaseExitReason::TARGET_VOLUMETRIC, actualOnly.rapidExit);
    TEST_ASSERT_EQUAL(PhaseExitReason::TARGET_VOLUMETRIC, actualOnly.exitReason);
    TEST_ASSERT_EQUAL_UINT32(6000, actualOnly.prewetPhaseMs);
    TEST_ASSERT_EQUAL_UINT32(16000, actualOnly.rapidPhaseMs);
    TEST_ASSERT_EQUAL_FLOAT(6.0f, actualOnly.prewetWeight);
    TEST_ASSERT_EQUAL_FLOAT(62.0f, actualOnly.rapidHandoffWeight);
    TEST_ASSERT_EQUAL_UINT32(27500, actualOnly.stopAt);
    TEST_ASSERT_TRUE(actualOnly.stopAt > predicted.stopAt);
    TEST_ASSERT_TRUE(actualOnly.cupWeight >= 80.0f); // zero tail waits for measured 80 g on identical scale samples
    TEST_ASSERT_TRUE(actualOnly.finishPhaseMs < 8000UL);
    TEST_ASSERT_TRUE(actualOnly.pumpedMl < 150.0f);
}

static void test_drain_tracks_slow_outflow_instead_of_refilling_to_the_guard() {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(examples[1], doc, profile));
    TEST_ASSERT_TRUE(profile.adaptive.drainLimited);
    TEST_ASSERT_FALSE(profile.phases[3].program.flow.empty());
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::VOLUMETRIC);
    process.updateScaleSample(fakeNow, 0);
    float cup = 0, pumped = 0;
    for (int i = 1; i <= 800; ++i) {
        // Model commanded flow as delivered water; the slow drain is independent.
        pumped += 0.1f * process.getPumpFlow();
        fakeNow += 100;
        if (i > 40)
            cup += 0.02f;
        process.updateWaterPumped(pumped);
        process.updateScaleSample(fakeNow, cup);
        process.updateVolume(cup);
        process.progress();
        TEST_ASSERT_FALSE(process.isAdaptivePumpPaused());
        TEST_ASSERT_TRUE(process.getEstimatedRetention() < 9.1f);
        if (i == 150)
            TEST_ASSERT_TRUE(process.getPumpFlow() < 0.5f);
        if (i >= 470) {
            TEST_ASSERT_EQUAL_UINT(3, process.phaseIndex);
            TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, process.getPumpFlow());
        }
    }
    for (int i = 0; i < 30; ++i) {
        pumped += 0.1f * process.getPumpFlow();
        fakeNow += 100;
        process.updateWaterPumped(pumped);
        process.updateScaleSample(fakeNow, cup);
    }
    TEST_ASSERT_EQUAL_FLOAT(0, process.getPumpFlow());
}

static void test_drain_guard_survives_dropout_then_slews_from_zero() {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(examples[1], doc, profile));
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::VOLUMETRIC);
    process.updateScaleSample(fakeNow, 0);
    for (int i = 0; i < 70; ++i) {
        fakeNow += 100;
        process.updateScaleSample(fakeNow, 0);
    }
    TEST_ASSERT_TRUE(process.getPumpFlow() > 1.0f);
    process.updateWaterPumped(16);
    TEST_ASSERT_TRUE(process.isAdaptivePumpPaused());
    fakeNow += 100;
    process.updateScaleSample(fakeNow, 4);
    fakeNow += 1600;
    process.updateScaleSample(fakeNow, 4);
    TEST_ASSERT_TRUE(process.isAdaptivePumpPaused());
    TEST_ASSERT_EQUAL_FLOAT(12, process.getEstimatedRetention());
    fakeNow += 100;
    process.updateScaleSample(fakeNow, 7);
    TEST_ASSERT_FALSE(process.isAdaptivePumpPaused());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.02f, process.getPumpFlow());
    fakeNow += 100;
    process.updateScaleSample(fakeNow, NAN);
    TEST_ASSERT_EQUAL_FLOAT(0, process.getPumpFlow());
}

static void test_program_round_trip_live_outputs_and_held_exit() {
    JsonDocument doc, rules;
    Profile seed;
    TEST_ASSERT_TRUE(readProfile(examples[1], doc, seed));
    TEST_ASSERT_FALSE(deserializeJson(rules, R"({
        "flow":["if","firstDrop",["min","baseFlow",["+",0.1,"outflow"]],0.5],
        "pressureLimit":["if",[">","weight",1],2,99],
        "temperature":["-", "temperature", ["*",2,"firstDrop"]],
        "exitWhen":["if",[">","phaseSeconds",4],["<","pressure",1],0]
    })"));
    doc["phases"][0]["program"] = rules;
    doc["phases"][0]["adaptive"]["holdDuration"] = 0.5;
    Profile parsed;
    TEST_ASSERT_TRUE(parseProfile(doc.as<JsonObject>(), parsed));
    JsonDocument saved;
    auto obj = saved.to<JsonObject>();
    writeProfile(obj, parsed);
    TEST_ASSERT_TRUE(saved["phases"][0]["program"] == rules.as<JsonVariantConst>());
    Profile restored;
    TEST_ASSERT_TRUE(parseProfile(obj, restored));
    fakeNow = 1000;
    BrewProcess process(restored, ProcessTarget::VOLUMETRIC);
    process.updateScaleSample(fakeNow, 0);
    for (int i = 1; i <= 40; ++i) {
        fakeNow += 100;
        process.updateScaleSample(fakeNow, 0);
    }
    TEST_ASSERT_EQUAL_FLOAT(0.5f, process.getPumpFlow());
    TEST_ASSERT_EQUAL_FLOAT(3, process.getPumpPressure());
    TEST_ASSERT_EQUAL_FLOAT(91, process.getTemperature());
    process.updatePressure(0.5f);
    fakeNow += 100;
    process.updateScaleSample(fakeNow, 2);
    TEST_ASSERT_EQUAL_FLOAT(2, process.getPumpPressure());
    TEST_ASSERT_EQUAL_FLOAT(89, process.getTemperature());
    TEST_ASSERT_EQUAL(PhaseExitReason::NONE, process.currentPhaseExitReason());
    fakeNow += 500;
    TEST_ASSERT_EQUAL(PhaseExitReason::TARGET_FLOW, process.currentPhaseExitReason());
    process.progress();
    TEST_ASSERT_EQUAL_UINT(1, process.phaseIndex);
    TEST_ASSERT_EQUAL_FLOAT(2.5f, process.getPumpPressure());
}

static void test_program_cannot_override_envelopes_or_zero_flow() {
    JsonDocument doc;
    Profile seed;
    TEST_ASSERT_TRUE(readProfile(examples[1], doc, seed));
    for (auto phase : doc["phases"].as<JsonArray>()) {
        auto rules = phase["program"].to<JsonObject>();
        rules["flow"] = 999;
        rules["pressureLimit"] = 999;
        rules["temperature"] = 999;
    }
    Profile profile;
    TEST_ASSERT_TRUE(parseProfile(doc.as<JsonObject>(), profile));
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::VOLUMETRIC);
    TEST_ASSERT_EQUAL_FLOAT(0, process.getPumpFlow());
    process.updateScaleSample(fakeNow, 0);
    for (int i = 1; i <= 70; ++i) {
        fakeNow += 100;
        process.updateScaleSample(fakeNow, 0);
    }
    TEST_ASSERT_TRUE(process.getPumpFlow() <= 1.2f);
    TEST_ASSERT_EQUAL_FLOAT(3, process.getPumpPressure());
    TEST_ASSERT_EQUAL_FLOAT(91, process.getTemperature());
    process.updateWaterPumped(17);
    TEST_ASSERT_EQUAL_FLOAT(0, process.getPumpFlow());
    profile.phases = {profile.phases.back()};
    BrewProcess drain(profile, ProcessTarget::TIME);
    drain.updateScaleSample(fakeNow, 0);
    fakeNow += 500;
    drain.updateScaleSample(fakeNow, 2);
    TEST_ASSERT_EQUAL_FLOAT(0, drain.getPumpFlow());
}

static void test_invalid_program_or_ambiguous_feedback_rejected() {
    JsonDocument doc;
    Profile seed;
    TEST_ASSERT_TRUE(readProfile(examples[1], doc, seed));
    for (const char *bad :
         {R"({"flow":"unknown"})", R"({"flow":["+",1]})", R"({"flow":["/",2,0]})", R"({"flow":["if",1,2]})", R"({"flow":true})",
          R"({"flow":10001})", R"({"power":100})", R"({"flow":["+",1,["+",1,["+",1,["+",1,["+",1,0]]]]]})", "{}", "null"}) {
        JsonDocument rules;
        TEST_ASSERT_FALSE(deserializeJson(rules, bad));
        doc["phases"][0]["program"] = rules;
        Profile rejected;
        TEST_ASSERT_FALSE_MESSAGE(parseProfile(doc.as<JsonObject>(), rejected), bad);
    }
    doc["phases"][0].remove("program");
    doc["adaptive"]["mode"] = "unknown";
    Profile invalidMode;
    TEST_ASSERT_FALSE(parseProfile(doc.as<JsonObject>(), invalidMode));
    doc["adaptive"]["mode"] = "drain";
    doc["adaptive"]["resumeRetentionMl"] = 16;
    Profile invalidGuard;
    TEST_ASSERT_FALSE(parseProfile(doc.as<JsonObject>(), invalidGuard));
    doc["adaptive"]["resumeRetentionMl"] = 9;
    doc["phases"][0]["adaptive"]["targetOutflow"] = 2;
    Profile invalidTarget;
    TEST_ASSERT_FALSE(parseProfile(doc.as<JsonObject>(), invalidTarget));
}

static void test_counter_loss_or_programmed_zero_pressure_stops_injection() {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(examples[1], doc, profile));
    doc["phases"][0]["program"]["pressureLimit"] = 0;
    Profile limited;
    TEST_ASSERT_TRUE(parseProfile(doc.as<JsonObject>(), limited));
    fakeNow = 1000;
    BrewProcess process(limited, ProcessTarget::VOLUMETRIC);
    process.updateScaleSample(fakeNow, 0);
    fakeNow += 500;
    process.updateScaleSample(fakeNow, 0);
    TEST_ASSERT_EQUAL_FLOAT(0, process.getPumpFlow());
    process.updateWaterPumped(2);
    process.updateWaterPumped(0);
    process.progress();
    TEST_ASSERT_FALSE(process.isActive());
    TEST_ASSERT_EQUAL(PhaseExitReason::SAFETY, process.lastExitReason);
}

static void test_program_ignores_sub_window_jitter_and_limits_complexity() {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(examples[1], doc, profile));
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::VOLUMETRIC);
    process.updateScaleSample(fakeNow, 0);
    for (int i = 1; i <= 100; ++i) {
        fakeNow += 10;
        process.updateScaleSample(fakeNow, i * 0.01f);
    }
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1, process.smoothedOutflow);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1, process.relativeScaleGain);

    std::string tree = "1";
    for (int i = 0; i < 3; ++i)
        tree = "[\"if\"," + tree + "," + tree + "," + tree + "]";
    JsonDocument rules;
    TEST_ASSERT_FALSE(deserializeJson(rules, tree));
    brew_program::Expression expr;
    TEST_ASSERT_FALSE(expr.compile(rules.as<JsonVariantConst>())); // 40 nodes
    TEST_ASSERT_TRUE(expr.empty());
}

static const char *timedExample = "docs/adaptive-brew/adaptive-timed-yield.json";

static void test_timed_yield_import_round_trip_and_conflicts() {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(timedExample, doc, profile));
    JsonDocument saved;
    auto obj = saved.to<JsonObject>();
    writeProfile(obj, profile);
    Profile restored;
    TEST_ASSERT_TRUE(parseProfile(obj, restored));
    TEST_ASSERT_EQUAL_FLOAT(30, restored.adaptive.targetShotSeconds);
    const auto rejects = [&]() {
        Profile parsed;
        return !parseProfile(doc.as<JsonObject>(), parsed);
    };
    auto settings = doc["adaptive"].as<JsonObject>();
    for (int value : {-1, 45, 46}) {
        settings["targetShotSeconds"] = value;
        TEST_ASSERT_TRUE(rejects());
    }
    settings["targetShotSeconds"] = "30";
    TEST_ASSERT_TRUE(rejects());
    settings["targetShotSeconds"] = nullptr;
    TEST_ASSERT_TRUE(rejects());
    settings["targetShotSeconds"] = 30.5f;
    TEST_ASSERT_FALSE(rejects());
    settings["mode"] = "drain";
    TEST_ASSERT_TRUE(rejects());
    settings["mode"] = "track";
    auto last = doc["phases"][1].as<JsonObject>();
    last["adaptive"]["fallbackDuration"] = 20;
    TEST_ASSERT_TRUE(rejects());
    last["adaptive"]["fallbackDuration"] = 0;
    last["adaptive"]["targetOutflow"] = 2;
    TEST_ASSERT_TRUE(rejects());
    last.remove("adaptive");
    last["pump"]["flow"] = 0;
    TEST_ASSERT_TRUE(rejects());
    last["pump"]["flow"] = 4;
    last["targets"][0]["operator"] = "lte";
    TEST_ASSERT_TRUE(rejects());
    last["targets"][0]["operator"] = "gte";
    last["targets"][0]["type"] = "ratio";
    doc["dose"] = 0;
    TEST_ASSERT_TRUE(rejects());
    doc["dose"] = 18;
    last["targets"][1]["type"] = "volumetric";
    last["targets"][1]["value"] = 36;
    TEST_ASSERT_TRUE(rejects());
    last.remove("targets");
    TEST_ASSERT_TRUE(rejects());
    settings["targetShotSeconds"] = 0;
    TEST_ASSERT_FALSE(rejects());
}

// Simple closed loop: pressure = resistance * delivered flow. Retain 8 ml
// before the first drops and quantize the scale to tenths of a gram.
static unsigned long replayTimedShot(Profile profile, float resistance, bool channel, bool timed) {
    if (!timed)
        profile.adaptive.targetShotSeconds = 0;
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::VOLUMETRIC);
    process.updateScaleSample(fakeNow, 0);
    float pumped = 0;
    float weight = 0;
    for (int i = 1; i <= 460 && process.isActive(); ++i) {
        if (channel && i == 180)
            resistance = 2;
        const auto &pump = process.currentPhase.pumpAdvanced;
        const float request = process.getPumpFlow();
        TEST_ASSERT_TRUE(request >= 0 && request <= pump.flow);
        TEST_ASSERT_TRUE(process.getPumpPressure() <= pump.pressure);
        pumped += std::min(request, process.getPumpPressure() / resistance) * 0.1f;
        weight = std::round(std::max(0.0f, pumped - 8) * 10) / 10;
        fakeNow += 100;
        process.updateWaterPumped(pumped);
        process.updateScaleSample(fakeNow, weight);
        process.updateVolume(weight);
        process.progress();
    }
    TEST_ASSERT_FALSE(process.isActive());
    if (weight >= 36) {
        TEST_ASSERT_FLOAT_WITHIN(0.4f, 36, weight);
        TEST_ASSERT_TRUE(process.lastExitReason == PhaseExitReason::TARGET_VOLUMETRIC);
    } else {
        TEST_ASSERT_TRUE(process.lastExitReason == PhaseExitReason::SAFETY);
        TEST_ASSERT_EQUAL_UINT(45000, fakeNow - 1000);
    }
    return fakeNow - 1000;
}

static void test_timed_yield_paces_fast_and_channeling_pucks_without_forcing_slow_ones() {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(timedExample, doc, profile));
    TEST_ASSERT_TRUE(replayTimedShot(profile, 2, false, false) < 15000);
    TEST_ASSERT_UINT_WITHIN(200, 30000, replayTimedShot(profile, 2, false, true));
    TEST_ASSERT_TRUE(replayTimedShot(profile, 8, true, false) < 26000);
    TEST_ASSERT_UINT_WITHIN(200, 30000, replayTimedShot(profile, 8, true, true));
    const auto slow = replayTimedShot(profile, 6.5f, false, false);
    TEST_ASSERT_TRUE(slow > 30000 && slow < 45000);
    TEST_ASSERT_EQUAL_UINT(slow, replayTimedShot(profile, 6.5f, false, true));
    TEST_ASSERT_EQUAL_UINT(45000, replayTimedShot(profile, 10000, false, true));
}

static void test_timed_yield_uses_shot_clock_adjusted_ratio_and_program_limits() {
    JsonDocument doc;
    Profile sample;
    TEST_ASSERT_TRUE(readProfile(timedExample, doc, sample));
    auto last = doc["phases"][1].as<JsonObject>();
    last["targets"][0]["type"] = "ratio";
    last["targets"][0]["value"] = 2;
    auto pressure = last["program"]["pressureLimit"].to<JsonArray>();
    pressure.add("-");
    pressure.add("targetWeight");
    pressure.add("targetShotSeconds");
    last["program"]["flow"] = 2.0f;
    Profile profile;
    TEST_ASSERT_TRUE(parseProfile(doc.as<JsonObject>(), profile));
    profile.adjustVolumetricTarget(2); // 19 g in, 38 g out
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::VOLUMETRIC);
    process.updateScaleSample(fakeNow, 0);
    for (int i = 1; i <= 50; ++i) {
        fakeNow += 100;
        process.updateScaleSample(fakeNow, 0);
        process.progress();
    }
    TEST_ASSERT_EQUAL_FLOAT(8, process.getPumpPressure());
    TEST_ASSERT_EQUAL_FLOAT(2, process.getPumpFlow()); // programmed ceiling before first drops
    fakeNow += 1000;
    process.updateScaleSample(fakeNow, 2);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.5f, process.getPumpFlow()); // 36 g left, 24 s left
    fakeNow += 1600;
    TEST_ASSERT_EQUAL_FLOAT(0, process.getPumpFlow());
    process.updateScaleSample(fakeNow, 3);
    TEST_ASSERT_EQUAL_FLOAT(0, process.getPumpFlow());
    fakeNow += 100;
    process.updateScaleSample(fakeNow, 3.1f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.1f, process.getPumpFlow());
    process.updateVolume(38);
    process.progress();
    TEST_ASSERT_TRUE(process.lastExitReason == PhaseExitReason::TARGET_RATIO);
    profile.removeVolumetricTarget();
    TEST_ASSERT_EQUAL_FLOAT(0, profile.adaptive.targetShotSeconds);
}

static void test_timed_yield_stops_if_final_weight_is_reached_in_an_earlier_phase() {
    JsonDocument doc;
    Profile profile;
    TEST_ASSERT_TRUE(readProfile(timedExample, doc, profile));
    fakeNow = 1000;
    BrewProcess process(profile, ProcessTarget::VOLUMETRIC);
    process.updateScaleSample(fakeNow, 0);
    for (int i = 1; i <= 3; ++i) {
        fakeNow += 1000;
        process.updateScaleSample(fakeNow, 12 * i);
        process.updateVolume(12 * i);
    }
    TEST_ASSERT_EQUAL_FLOAT(0, process.getPumpFlow());
    process.progress();
    TEST_ASSERT_FALSE(process.isActive());
    TEST_ASSERT_EQUAL_UINT(0, process.phaseIndex);
    TEST_ASSERT_TRUE(process.lastExitReason == PhaseExitReason::TARGET_VOLUMETRIC);
}

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_timed_yield_stops_if_final_weight_is_reached_in_an_earlier_phase);
    RUN_TEST(test_timed_yield_import_round_trip_and_conflicts);
    RUN_TEST(test_timed_yield_paces_fast_and_channeling_pucks_without_forcing_slow_ones);
    RUN_TEST(test_timed_yield_uses_shot_clock_adjusted_ratio_and_program_limits);
    RUN_TEST(test_counter_loss_or_programmed_zero_pressure_stops_injection);
    RUN_TEST(test_program_ignores_sub_window_jitter_and_limits_complexity);
    RUN_TEST(test_drain_tracks_slow_outflow_instead_of_refilling_to_the_guard);
    RUN_TEST(test_drain_guard_survives_dropout_then_slews_from_zero);
    RUN_TEST(test_program_round_trip_live_outputs_and_held_exit);
    RUN_TEST(test_program_cannot_override_envelopes_or_zero_flow);
    RUN_TEST(test_invalid_program_or_ambiguous_feedback_rejected);
    RUN_TEST(test_example_profiles_parse_write_and_reparse);
    RUN_TEST(test_explicit_zero_caps_reject_and_legacy_profile_stays_disabled);
    RUN_TEST(test_both_example_replays_cover_early_no_drip_stale_and_signed_feedback);
    RUN_TEST(test_gravity_drawdown_exits_on_measured_pressure_and_low_outflow);
    RUN_TEST(test_live_tail_prediction_replaces_legacy_model_delay);
    RUN_TEST(test_real_rapid_profile_stops_on_predicted_80g_before_caps);
    RUN_TEST(test_example_replays_reach_drawdown_before_shot_cap);
    RUN_TEST(test_retention_estimate_survives_phase_boundary);
    RUN_TEST(test_shot_wide_retention_guard_hysteresis_pauses_and_resumes);
    RUN_TEST(test_adaptive_pump_dispatch_fails_closed);
    return UNITY_END();
}
