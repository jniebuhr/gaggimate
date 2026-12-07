// Unit tests: the dose-in a finished grind leaves for the next shot (display/core/GrindDose.h). Host-side, no ESP32
// runtime - pio test -e native -f test_grind_dose.

#include <unity.h>

#include <display/core/GrindDose.h>
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

void setUp() {}
void tearDown() {}

using Tracker = GbwGrindTracker;

static GrindProgress grinderState(GrinderState state, bool leadIn = false) {
    GrindProgress p;
    p.state = state;
    p.leadIn = leadIn;
    p.weightValid = true;
    p.weight = 5.0f;
    return p;
}

static GrindProgress withResult(GrindProgress p, uint32_t seq, const std::string &code, float finalWeight, bool settled) {
    p.hasResult = true;
    p.result.seq = seq;
    p.result.code = code;
    p.result.target = 18.0f;
    p.result.finalWeight = finalWeight;
    p.result.weightSettled = settled;
    return p;
}

// A grind that ran on the grinder and ended with the given result.
static Tracker finishedGrind(const std::string &code, float finalWeight, bool settled) {
    Tracker t(18.0f, 0, 0);
    t.update(10, true, grinderState(GrinderState::GRINDING));
    t.update(20, true, withResult(grinderState(GrinderState::IDLE), 1, code, finalWeight, settled));
    return t;
}

// --- rounding and range --------------------------------------------------------------------------------------------

static void test_dose_is_rounded_to_a_tenth() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.1f, roundGrindDose(18.1f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.1f, roundGrindDose(18.06f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.0f, roundGrindDose(17.96f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.0f, roundGrindDose(18.0f));
}

static void test_dose_range_is_one_to_one_hundred_grams() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, roundGrindDose(1.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 100.0f, roundGrindDose(100.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, roundGrindDose(1.04f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, roundGrindDose(0.9f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, roundGrindDose(0.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, roundGrindDose(-18.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, roundGrindDose(100.1f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, roundGrindDose(1e30f));
}

static void test_non_finite_doses_are_rejected() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, roundGrindDose(NAN));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, roundGrindDose(INFINITY));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, roundGrindDose(-INFINITY));
}

// --- grind-by-weight ----------------------------------------------------------------------------------------------

static void test_settled_normal_results_give_the_ground_weight() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.1f, gbwGrindDose(finishedGrind("OK", 18.1f, true)));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 19.4f, gbwGrindDose(finishedGrind("OVERSHOOT", 19.4f, true)));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 17.6f, gbwGrindDose(finishedGrind("MAX_PULSES", 17.6f, true)));
}

static void test_unsettled_weight_gives_no_value() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gbwGrindDose(finishedGrind("OK", 18.1f, false)));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gbwGrindDose(finishedGrind("OVERSHOOT", 19.4f, false)));
}

static void test_interrupted_or_faulted_grinds_give_no_value() {
    for (const char *code : {"STOPPED", "TIMEOUT", "ERR_STALLED", "ERR_NO_FLOW", "ERR_SENSOR", "ERR_TARE", "ERR_MOTOR",
                             "ERR_NEG_WEIGHT", "UPDATE", "ERR_FUTURE", "", "ok"}) {
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, 0.0f, gbwGrindDose(finishedGrind(code, 18.1f, true)), code);
    }
}

static void test_a_result_without_a_usable_weight_gives_no_value() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gbwGrindDose(finishedGrind("OK", 0.5f, true)));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gbwGrindDose(finishedGrind("OK", NAN, true)));
}

static void test_a_grind_that_did_not_end_by_its_result_gives_no_value() {
    Tracker none(18.0f, 0, 0);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gbwGrindDose(none));

    Tracker stopped(18.0f, 0, 0);
    stopped.update(10, true, grinderState(GrinderState::GRINDING));
    stopped.stop(20);
    TEST_ASSERT_TRUE(stopped.endReason() == Tracker::End::STOPPED);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gbwGrindDose(stopped));

    Tracker linkLost(18.0f, 0, 0);
    linkLost.update(10, true, grinderState(GrinderState::GRINDING));
    linkLost.update(20, false, GrindProgress());
    TEST_ASSERT_TRUE(linkLost.endReason() == Tracker::End::LINK_LOST);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gbwGrindDose(linkLost));

    Tracker timedOut(18.0f, 0, 0);
    timedOut.update(Tracker::START_WAIT_MS, true, grinderState(GrinderState::IDLE));
    TEST_ASSERT_TRUE(timedOut.endReason() == Tracker::End::START_TIMEOUT);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gbwGrindDose(timedOut));
}

// --- scale grind --------------------------------------------------------------------------------------------------

static void test_volumetric_scale_grind_within_tolerance_counts() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.0f, scaleGrindDose(true, 18.0f, 18.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 19.4f, scaleGrindDose(true, 18.0f, 19.4f)); // above the target
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 17.0f, scaleGrindDose(true, 18.0f, 17.0f)); // exactly 1.0 g below: inclusive
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 17.0f, scaleGrindDose(true, 18.0f, 17.04f)); // rounds to 17.0, still inclusive
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 17.1f, scaleGrindDose(true, 18.0f, 17.1f));
}

static void test_scale_grind_more_than_tolerance_below_target_gives_no_value() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, scaleGrindDose(true, 18.0f, 16.9f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, scaleGrindDose(true, 18.0f, 16.94f)); // rounds to 16.9
}

static void test_time_based_grind_gives_no_value() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, scaleGrindDose(false, 18.0f, 18.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, scaleGrindDose(false, 18.0f, 19.4f));
}

static void test_scale_grind_needs_a_usable_target_and_weight() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, scaleGrindDose(true, 0.0f, 18.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, scaleGrindDose(true, NAN, 18.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, scaleGrindDose(true, 18.0f, NAN));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, scaleGrindDose(true, 18.0f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, scaleGrindDose(true, 18.0f, INFINITY));
}

// --- the value a shot note takes ------------------------------------------------------------------------------------

static void test_shot_note_takes_the_grind_dose_or_falls_back_to_the_profile() {
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.1f, shotNoteDose(18.1f, 18.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.0f, shotNoteDose(0.0f, 18.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, shotNoteDose(0.0f, 0.0f));
}

static void test_shot_note_dose_source() {
    TEST_ASSERT_EQUAL_STRING("grind", shotNoteDoseSource(18.1f, 18.0f));
    TEST_ASSERT_EQUAL_STRING("grind", shotNoteDoseSource(18.1f, 0.0f));
    TEST_ASSERT_EQUAL_STRING("profile", shotNoteDoseSource(0.0f, 18.0f));
    TEST_ASSERT_NULL(shotNoteDoseSource(0.0f, 0.0f));
}

static void test_dose_source_exists_exactly_when_the_note_dose_is_positive() {
    const float values[] = {-5.0f, -0.1f, 0.0f, 0.1f, 18.0f, 18.1f, 100.0f, NAN};
    for (float grind : values) {
        for (float profile : values) {
            const bool hasDose = shotNoteDose(grind, profile) > 0.0f;
            TEST_ASSERT_EQUAL(hasDose, shotNoteDoseSource(grind, profile) != nullptr);
        }
    }
}

// --- doseInSource resolution on note save ---------------------------------------------------------------------------

static void test_changed_dose_is_manual_regardless_of_incoming_source() {
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", "grind", "19.0", "grind"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", "profile", "19.0", "profile"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", "grind", "19.0", "manual"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", "grind", "19.0", nullptr));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", nullptr, "19.0", "bogus"));
}

static void test_dose_change_boundary_is_five_hundredths() {
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", "grind", "18.05", "grind"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", "grind", "17.95", "grind"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.1", "grind", "18.15", "grind"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.15", "grind", "18.1", "grind"));
    TEST_ASSERT_EQUAL_STRING("grind", resolveDoseInSource("18.0", "grind", "18.04", "grind"));
    TEST_ASSERT_EQUAL_STRING("grind", resolveDoseInSource("18.0", "grind", "17.96", "grind"));
}

static void test_unchanged_dose_keeps_a_valid_incoming_source() {
    TEST_ASSERT_EQUAL_STRING("grind", resolveDoseInSource("18.0", "profile", "18.0", "grind"));
    TEST_ASSERT_EQUAL_STRING("profile", resolveDoseInSource("18.0", "grind", "18.0", "profile"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", "grind", "18.0", "manual"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", nullptr, "18.0", "manual"));
}

static void test_unchanged_dose_falls_back_to_stored_source_then_none() {
    TEST_ASSERT_EQUAL_STRING("grind", resolveDoseInSource("18.0", "grind", "18.0", nullptr));
    TEST_ASSERT_EQUAL_STRING("profile", resolveDoseInSource("18.0", "profile", "18.0", ""));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("18.0", "manual", "18.0", nullptr));
    // Legacy shot: no valid source anywhere stays unmarked.
    TEST_ASSERT_NULL(resolveDoseInSource("18.0", nullptr, "18.0", nullptr));
    TEST_ASSERT_NULL(resolveDoseInSource("18.0", "", "18.0", ""));
    TEST_ASSERT_NULL(resolveDoseInSource("18.0", "bogus", "18.0", "other"));
}

static void test_unusable_incoming_dose_gives_no_source() {
    const char *bad[] = {nullptr, "", "0", "abc", "nan", "inf", "-5", "1e7"};
    for (const char *dose : bad) {
        TEST_ASSERT_NULL_MESSAGE(resolveDoseInSource("18.0", "grind", dose, "grind"), dose ? dose : "(null)");
        TEST_ASSERT_NULL_MESSAGE(resolveDoseInSource(nullptr, nullptr, dose, "manual"), dose ? dose : "(null)");
    }
}

static void test_missing_or_invalid_stored_dose_with_valid_incoming_is_manual() {
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource(nullptr, "grind", "18.0", "grind"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("", "grind", "18.0", "grind"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("abc", "profile", "18.0", "profile"));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("0", "grind", "18.0", nullptr));
    TEST_ASSERT_EQUAL_STRING("manual", resolveDoseInSource("-5", nullptr, "18.0", nullptr));
}

static void test_bogus_incoming_source_falls_back_to_stored() {
    TEST_ASSERT_EQUAL_STRING("profile", resolveDoseInSource("18.0", "profile", "18.0", "bogus"));
    TEST_ASSERT_EQUAL_STRING("grind", resolveDoseInSource("18.0", "grind", "18.0", "GRIND"));
    TEST_ASSERT_NULL(resolveDoseInSource("18.0", "bogus", "18.0", "bogus"));
}

// --- pending dose ---------------------------------------------------------------------------------------------------

static void test_empty_pending_dose_peeks_as_none() {
    PendingGrindDose pending;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.peek().grams);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.take());
}

static void test_set_then_peek_keeps_the_value() {
    PendingGrindDose pending;
    pending.set(18.1f);
    const PendingGrindDose::Peek first = pending.peek();
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.1f, first.grams);
    // Peeking does not consume.
    const PendingGrindDose::Peek again = pending.peek();
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.1f, again.grams);
    TEST_ASSERT_EQUAL_UINT16(first.generation, again.generation);
}

static void test_consume_with_the_current_generation_clears_it() {
    PendingGrindDose pending;
    pending.set(18.1f);
    const PendingGrindDose::Peek peek = pending.peek();
    TEST_ASSERT_TRUE(pending.consumeIfGeneration(peek.generation));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.peek().grams);
    // Nothing left to consume.
    TEST_ASSERT_FALSE(pending.consumeIfGeneration(peek.generation));
}

static void test_a_newer_grind_is_not_consumed_by_an_older_peek() {
    PendingGrindDose pending;
    pending.set(18.1f);
    const PendingGrindDose::Peek old = pending.peek();
    pending.set(19.4f); // a new grind replaces the value
    TEST_ASSERT_FALSE(pending.consumeIfGeneration(old.generation));
    const PendingGrindDose::Peek current = pending.peek();
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 19.4f, current.grams);
    TEST_ASSERT_TRUE(pending.consumeIfGeneration(current.generation));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.take());
}

static void test_the_same_value_set_again_is_a_new_generation() {
    PendingGrindDose pending;
    pending.set(18.1f);
    const PendingGrindDose::Peek old = pending.peek();
    pending.set(18.1f);
    TEST_ASSERT_FALSE(pending.consumeIfGeneration(old.generation));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.1f, pending.peek().grams);
}

static void test_a_clear_invalidates_an_older_peek() {
    PendingGrindDose pending;
    pending.set(18.1f);
    const PendingGrindDose::Peek old = pending.peek();
    pending.clear();
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.peek().grams);
    TEST_ASSERT_FALSE(pending.consumeIfGeneration(old.generation));
    pending.set(17.5f);
    TEST_ASSERT_FALSE(pending.consumeIfGeneration(old.generation));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 17.5f, pending.peek().grams);
}

static void test_an_unusable_value_clears_the_pending_dose() {
    PendingGrindDose pending;
    pending.set(18.1f);
    pending.set(0.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.peek().grams);
    pending.set(18.1f);
    pending.set(NAN);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.peek().grams);
    pending.set(18.1f);
    pending.set(150.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.peek().grams);
}

static void test_take_returns_and_clears_the_value() {
    PendingGrindDose pending;
    pending.set(18.1f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.1f, pending.take());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.take());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.peek().grams);
}

static void test_generation_advances_on_every_set_and_clear() {
    PendingGrindDose pending;
    const PendingGrindDose::Generation start = pending.peek().generation;
    pending.set(18.1f);
    const PendingGrindDose::Generation afterSet = pending.peek().generation;
    TEST_ASSERT_NOT_EQUAL(start, afterSet);
    pending.clear();
    TEST_ASSERT_NOT_EQUAL(afterSet, pending.peek().generation);
}

// Two threads: a grind that keeps replacing the value (loop task) and a shot that peeks and consumes (history task). Each
// consumed value is the peeked one and is always one of the values set. The writer keeps going until the reader has
// consumed enough values; the deadline only fails the test on a timeout, not on timing.
static void test_two_threads_never_see_a_torn_value() {
    PendingGrindDose pending;
    const std::vector<float> values = {18.1f, 19.4f, 17.6f};
    const int wanted = 1000;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    std::atomic<int> consumed{0};
    std::atomic<bool> readerDone{false};
    std::atomic<bool> valid{true};
    std::thread writer([&]() {
        for (int i = 0; !readerDone.load() && std::chrono::steady_clock::now() < deadline; i++) {
            pending.set(values[i % values.size()]);
        }
    });
    std::thread reader([&]() {
        while (consumed.load() < wanted && std::chrono::steady_clock::now() < deadline) {
            const PendingGrindDose::Peek peek = pending.peek();
            if (peek.grams > 0.0f && pending.consumeIfGeneration(peek.generation)) {
                bool known = false;
                for (float value : values) {
                    known = known || value == peek.grams;
                }
                valid = valid && known;
                consumed++;
            }
        }
        readerDone = true;
    });
    reader.join();
    writer.join();
    TEST_ASSERT_TRUE_MESSAGE(consumed.load() >= wanted, "reader timed out before consuming enough values");
    TEST_ASSERT_TRUE(valid.load());
}

// Deterministic peek -> consumeIfGeneration after the threads are gone, independent of the race above.
static void test_peek_then_consume_after_threads_is_deterministic() {
    PendingGrindDose pending;
    pending.set(19.4f);
    const PendingGrindDose::Peek peek = pending.peek();
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 19.4f, peek.grams);
    TEST_ASSERT_TRUE(pending.consumeIfGeneration(peek.generation));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, pending.peek().grams);
    TEST_ASSERT_FALSE(pending.consumeIfGeneration(peek.generation));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_dose_is_rounded_to_a_tenth);
    RUN_TEST(test_dose_range_is_one_to_one_hundred_grams);
    RUN_TEST(test_non_finite_doses_are_rejected);
    RUN_TEST(test_settled_normal_results_give_the_ground_weight);
    RUN_TEST(test_unsettled_weight_gives_no_value);
    RUN_TEST(test_interrupted_or_faulted_grinds_give_no_value);
    RUN_TEST(test_a_result_without_a_usable_weight_gives_no_value);
    RUN_TEST(test_a_grind_that_did_not_end_by_its_result_gives_no_value);
    RUN_TEST(test_volumetric_scale_grind_within_tolerance_counts);
    RUN_TEST(test_scale_grind_more_than_tolerance_below_target_gives_no_value);
    RUN_TEST(test_time_based_grind_gives_no_value);
    RUN_TEST(test_scale_grind_needs_a_usable_target_and_weight);
    RUN_TEST(test_shot_note_takes_the_grind_dose_or_falls_back_to_the_profile);
    RUN_TEST(test_shot_note_dose_source);
    RUN_TEST(test_dose_source_exists_exactly_when_the_note_dose_is_positive);
    RUN_TEST(test_changed_dose_is_manual_regardless_of_incoming_source);
    RUN_TEST(test_dose_change_boundary_is_five_hundredths);
    RUN_TEST(test_unchanged_dose_keeps_a_valid_incoming_source);
    RUN_TEST(test_unchanged_dose_falls_back_to_stored_source_then_none);
    RUN_TEST(test_unusable_incoming_dose_gives_no_source);
    RUN_TEST(test_missing_or_invalid_stored_dose_with_valid_incoming_is_manual);
    RUN_TEST(test_bogus_incoming_source_falls_back_to_stored);
    RUN_TEST(test_empty_pending_dose_peeks_as_none);
    RUN_TEST(test_set_then_peek_keeps_the_value);
    RUN_TEST(test_consume_with_the_current_generation_clears_it);
    RUN_TEST(test_a_newer_grind_is_not_consumed_by_an_older_peek);
    RUN_TEST(test_the_same_value_set_again_is_a_new_generation);
    RUN_TEST(test_a_clear_invalidates_an_older_peek);
    RUN_TEST(test_an_unusable_value_clears_the_pending_dose);
    RUN_TEST(test_take_returns_and_clears_the_value);
    RUN_TEST(test_generation_advances_on_every_set_and_clear);
    RUN_TEST(test_two_threads_never_see_a_torn_value);
    RUN_TEST(test_peek_then_consume_after_threads_is_deterministic);
    return UNITY_END();
}
