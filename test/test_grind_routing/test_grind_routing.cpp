// Unit tests: routing and gating of grind by weight (display/core/GrindRouting.h) and the tracker that follows a grind a
// grinder runs on its own scale. Host-side, no ESP32 runtime - pio test -e native -f test_grind_routing.

#include <unity.h>

#include <display/core/GrindRouting.h>

void setUp() {}
void tearDown() {}

using Tracker = GbwGrindTracker;

static GrindProgress progress(GrinderState state, bool leadIn = false, float weight = 0.0f) {
    GrindProgress p;
    p.state = state;
    p.leadIn = leadIn;
    p.weightValid = true;
    p.weight = weight;
    return p;
}

static GrindProgress withResult(GrindProgress p, uint32_t seq, const char *code, float finalWeight) {
    p.hasResult = true;
    p.result.seq = seq;
    p.result.code = code;
    p.result.finalWeight = finalWeight;
    p.result.target = 18.0f;
    return p;
}

// --- routing -------------------------------------------------------------------------------------------------------

static void test_time_mode_always_runs_the_relay() {
    TEST_ASSERT_EQUAL(GrindRoute::TIME, chooseGrindRoute(false, true, true));
    TEST_ASSERT_EQUAL(GrindRoute::TIME, chooseGrindRoute(false, false, true));
    TEST_ASSERT_EQUAL(GrindRoute::TIME, chooseGrindRoute(false, true, false));
}

static void test_weight_mode_without_a_grinder_is_unchanged() {
    TEST_ASSERT_EQUAL(GrindRoute::SCALE, chooseGrindRoute(true, false, true));
    TEST_ASSERT_EQUAL(GrindRoute::TIME, chooseGrindRoute(true, false, false));
}

static void test_grind_by_weight_wins_over_a_scale() {
    TEST_ASSERT_EQUAL(GrindRoute::GRIND_BY_WEIGHT, chooseGrindRoute(true, true, true));
    TEST_ASSERT_EQUAL(GrindRoute::GRIND_BY_WEIGHT, chooseGrindRoute(true, true, false));
}

static void test_weight_option_needs_a_grinder_or_a_scale() {
    TEST_ASSERT_TRUE(isGrindWeightAvailable(true, false));
    TEST_ASSERT_TRUE(isGrindWeightAvailable(false, true));
    TEST_ASSERT_TRUE(isGrindWeightAvailable(true, true));
    TEST_ASSERT_FALSE(isGrindWeightAvailable(false, false));
}

static void test_target_range_uses_tenths_like_the_driver() {
    TEST_ASSERT_TRUE(isGrindTargetInRange(5.0f, 5.0f, 60.0f));
    TEST_ASSERT_TRUE(isGrindTargetInRange(60.0f, 5.0f, 60.0f));
    TEST_ASSERT_TRUE(isGrindTargetInRange(18.0f, 5.0f, 60.0f));
    TEST_ASSERT_TRUE(isGrindTargetInRange(4.96f, 5.0f, 60.0f)); // rounds to 5.0
    TEST_ASSERT_FALSE(isGrindTargetInRange(4.94f, 5.0f, 60.0f));
    TEST_ASSERT_FALSE(isGrindTargetInRange(60.06f, 5.0f, 60.0f)); // rounds to 60.1
    TEST_ASSERT_FALSE(isGrindTargetInRange(70.0f, 5.0f, 60.0f));
    TEST_ASSERT_FALSE(isGrindTargetInRange(NAN, 5.0f, 60.0f));
    TEST_ASSERT_FALSE(isGrindTargetInRange(18.0f, 0.0f, 0.0f)); // grinder gave no limits
}

static void test_profile_dose_becomes_the_grind_target_only_for_a_capable_grinder() {
    TEST_ASSERT_EQUAL_FLOAT(18.0f, grindTargetFromProfile(18.0f, true, 5.0f, 60.0f));
    TEST_ASSERT_TRUE(grindTargetFromProfile(4.96f, true, 5.0f, 60.0f) > 0.0f); // rounds into range like the driver
    TEST_ASSERT_TRUE(grindTargetFromProfile(18.0f, false, 5.0f, 60.0f) < 0.0f); // scale / time users: no change
    TEST_ASSERT_TRUE(grindTargetFromProfile(0.0f, true, 5.0f, 60.0f) < 0.0f);   // profile without dose
    TEST_ASSERT_TRUE(grindTargetFromProfile(-1.0f, true, 5.0f, 60.0f) < 0.0f);
    TEST_ASSERT_TRUE(grindTargetFromProfile(NAN, true, 5.0f, 60.0f) < 0.0f);
    TEST_ASSERT_TRUE(grindTargetFromProfile(4.94f, true, 5.0f, 60.0f) < 0.0f);  // out of range
    TEST_ASSERT_TRUE(grindTargetFromProfile(70.0f, true, 5.0f, 60.0f) < 0.0f);
    TEST_ASSERT_TRUE(grindTargetFromProfile(18.0f, true, 0.0f, 0.0f) < 0.0f);   // grinder gave no limits
}

static void test_start_is_not_sent_into_a_running_grind_or_a_blocked_grinder() {
    GrindProgress idle = progress(GrinderState::IDLE);
    TEST_ASSERT_EQUAL_STRING("", grindStartBlockReason(idle).c_str());
    TEST_ASSERT_EQUAL_STRING("BUSY", grindStartBlockReason(progress(GrinderState::GRINDING)).c_str());
    TEST_ASSERT_EQUAL_STRING("BUSY", grindStartBlockReason(progress(GrinderState::BUSY, true)).c_str());
    GrindProgress blocked = idle;
    blocked.blocked = "NOT_READY";
    TEST_ASSERT_EQUAL_STRING("NOT_READY", grindStartBlockReason(blocked).c_str());
}

// --- tracker -------------------------------------------------------------------------------------------------------

static void test_normal_grind_runs_lead_in_grinding_and_ends_with_the_result() {
    Tracker t(18.0f, 4, 1000);
    TEST_ASSERT_TRUE(t.isActive());
    TEST_ASSERT_FALSE(t.update(1100, true, progress(GrinderState::IDLE)));
    TEST_ASSERT_TRUE(t.isActive());
    TEST_ASSERT_EQUAL(Tracker::Phase::STARTING, t.phase());

    TEST_ASSERT_FALSE(t.update(1200, true, progress(GrinderState::BUSY, true, 0.0f)));
    TEST_ASSERT_EQUAL(Tracker::Phase::LEAD_IN, t.phase());
    TEST_ASSERT_FALSE(t.update(4300, true, progress(GrinderState::GRINDING, false, 2.5f)));
    TEST_ASSERT_EQUAL(Tracker::Phase::GRINDING, t.phase());
    TEST_ASSERT_TRUE(t.hasWeight());
    TEST_ASSERT_EQUAL_FLOAT(2.5f, t.weight());
    TEST_ASSERT_FALSE(t.update(9000, true, progress(GrinderState::GRINDING, false, 17.2f)));
    TEST_ASSERT_EQUAL_FLOAT(17.2f, t.weight());

    // The grinder leaves the grind; the result follows in the same or a later report.
    TEST_ASSERT_FALSE(t.update(9500, true, progress(GrinderState::BUSY, false, 18.1f)));
    TEST_ASSERT_FALSE(t.isActive());
    TEST_ASSERT_EQUAL(Tracker::End::DONE, t.endReason());
    TEST_ASSERT_FALSE(t.isComplete(9600)); // waits a moment for the result
    TEST_ASSERT_FALSE(t.update(9700, true, withResult(progress(GrinderState::IDLE, false, 18.1f), 5, "OK", 18.2f)));
    TEST_ASSERT_TRUE(t.hasResult());
    TEST_ASSERT_EQUAL_FLOAT(18.2f, t.weight()); // settled weight replaces the live one
    TEST_ASSERT_TRUE(t.isComplete(9700));
}

static void test_missing_result_does_not_hold_the_process_for_ever() {
    Tracker t(18.0f, 0, 0);
    t.update(100, true, progress(GrinderState::GRINDING, false, 1.0f));
    t.update(200, true, progress(GrinderState::IDLE, false, 18.0f));
    TEST_ASSERT_FALSE(t.isActive());
    TEST_ASSERT_FALSE(t.isComplete(200 + Tracker::RESULT_WAIT_MS - 1));
    TEST_ASSERT_TRUE(t.isComplete(200 + Tracker::RESULT_WAIT_MS));
    TEST_ASSERT_FALSE(t.hasResult());
}

static void test_a_result_from_an_earlier_grind_is_not_ours() {
    Tracker t(18.0f, 7, 0);
    GrindProgress old = withResult(progress(GrinderState::IDLE), 7, "OK", 18.0f);
    TEST_ASSERT_FALSE(t.update(100, true, old));
    TEST_ASSERT_TRUE(t.isActive()); // an old result alone neither ends nor completes the grind
    t.update(200, true, progress(GrinderState::GRINDING, false, 3.0f));
    t.update(300, true, old); // the result of the grind before, still the last one
    TEST_ASSERT_TRUE(t.isActive() || !t.hasResult());
    TEST_ASSERT_FALSE(t.hasResult());
}

static void test_a_fast_grind_that_was_missed_between_reports_ends_by_its_result() {
    Tracker t(18.0f, 7, 0);
    TEST_ASSERT_FALSE(t.update(100, true, withResult(progress(GrinderState::IDLE), 8, "OK", 18.0f)));
    TEST_ASSERT_FALSE(t.isActive());
    TEST_ASSERT_EQUAL(Tracker::End::DONE, t.endReason());
    TEST_ASSERT_TRUE(t.hasResult());
}

static void test_refused_start_ends_cleanly_without_a_stop() {
    Tracker t(18.0f, 0, 0);
    GrindProgress p = progress(GrinderState::IDLE);
    p.startError = "NOT_READY";
    TEST_ASSERT_FALSE(t.update(100, true, p)); // a refusal: no grind of ours, so nothing to stop
    TEST_ASSERT_FALSE(t.isActive());
    TEST_ASSERT_EQUAL(Tracker::End::START_REFUSED, t.endReason());
    TEST_ASSERT_EQUAL_STRING("NOT_READY", t.error().c_str());
    TEST_ASSERT_TRUE(t.isComplete(100));
}

static void test_unanswered_start_ends_and_asks_for_a_stop() {
    Tracker t(18.0f, 0, 0);
    GrindProgress p = progress(GrinderState::IDLE);
    p.startError = "TIMEOUT";
    TEST_ASSERT_TRUE(t.update(100, true, p));
    TEST_ASSERT_FALSE(t.isActive());
    Tracker u(18.0f, 0, 0);
    p.startError = "SEND_FAILED";
    TEST_ASSERT_TRUE(u.update(100, true, p));
}

static void test_start_that_never_shows_activity_times_out_with_a_stop() {
    Tracker t(18.0f, 0, 5000);
    TEST_ASSERT_FALSE(t.update(5000 + Tracker::START_WAIT_MS - 1, true, progress(GrinderState::IDLE)));
    TEST_ASSERT_TRUE(t.isActive());
    TEST_ASSERT_TRUE(t.update(5000 + Tracker::START_WAIT_MS, true, progress(GrinderState::IDLE)));
    TEST_ASSERT_FALSE(t.isActive());
    TEST_ASSERT_EQUAL(Tracker::End::START_TIMEOUT, t.endReason());
}

static void test_start_wait_survives_the_millis_wrap() {
    Tracker t(18.0f, 0, 0xFFFFFF00u);
    TEST_ASSERT_FALSE(t.update(0x00000100u, true, progress(GrinderState::IDLE)));
    TEST_ASSERT_TRUE(t.isActive());
    TEST_ASSERT_TRUE(t.update(0xFFFFFF00u + Tracker::START_WAIT_MS, true, progress(GrinderState::IDLE)));
}

static void test_link_loss_ends_the_grind_in_lead_in_and_while_grinding() {
    Tracker a(18.0f, 0, 0);
    a.update(100, true, progress(GrinderState::BUSY, true));
    TEST_ASSERT_FALSE(a.update(200, false, progress(GrinderState::BUSY, true)));
    TEST_ASSERT_FALSE(a.isActive());
    TEST_ASSERT_EQUAL(Tracker::End::LINK_LOST, a.endReason());
    TEST_ASSERT_TRUE(a.isComplete(200));

    Tracker b(18.0f, 0, 0);
    b.update(100, true, progress(GrinderState::GRINDING, false, 4.0f));
    b.update(200, false, progress(GrinderState::GRINDING, false, 4.0f));
    TEST_ASSERT_EQUAL(Tracker::End::LINK_LOST, b.endReason());
    TEST_ASSERT_EQUAL_FLOAT(4.0f, b.weight()); // the last weight stays readable
}

static void test_user_stop_ends_at_once_and_is_final() {
    Tracker t(18.0f, 0, 0);
    t.update(100, true, progress(GrinderState::GRINDING, false, 4.0f));
    t.stop(150);
    TEST_ASSERT_FALSE(t.isActive());
    TEST_ASSERT_EQUAL(Tracker::End::STOPPED, t.endReason());
    TEST_ASSERT_TRUE(t.isComplete(150));
    // Later reports do not revive it and a second stop changes nothing.
    t.update(200, true, progress(GrinderState::GRINDING, false, 5.0f));
    t.stop(300);
    TEST_ASSERT_FALSE(t.isActive());
    TEST_ASSERT_EQUAL(Tracker::End::STOPPED, t.endReason());
    TEST_ASSERT_EQUAL_UINT32(150, t.endTime());
}

static void test_stop_during_lead_in_before_any_grinding() {
    Tracker t(18.0f, 0, 0);
    t.update(100, true, progress(GrinderState::BUSY, true));
    t.stop(500);
    TEST_ASSERT_FALSE(t.isActive());
    TEST_ASSERT_EQUAL(Tracker::End::STOPPED, t.endReason());
}

static void test_invalid_weight_keeps_the_last_reading() {
    Tracker t(18.0f, 0, 0);
    t.update(100, true, progress(GrinderState::GRINDING, false, 6.0f));
    GrindProgress p = progress(GrinderState::GRINDING, false, 0.0f);
    p.weightValid = false;
    t.update(200, true, p);
    TEST_ASSERT_EQUAL_FLOAT(6.0f, t.weight());
}

static void test_relay_availability_matches_the_grind_tab_rule() {
    TEST_ASSERT_TRUE(grindRelayAvailable(true, true, false));   // smart-grind plug
    TEST_ASSERT_TRUE(grindRelayAvailable(false, false, true));  // alt relay set to grind
    TEST_ASSERT_FALSE(grindRelayAvailable(false, true, true));  // dual boiler has no alt relay for grinding
    TEST_ASSERT_FALSE(grindRelayAvailable(false, false, false));
}

static void test_a_grinder_without_a_relay_forces_the_weight_mode() {
    TEST_ASSERT_TRUE(effectiveGrindWeightMode(false, true, false));  // time chosen, but nothing could run it
    TEST_ASSERT_FALSE(effectiveGrindWeightMode(false, true, true));  // relay present: the user's choice stands
    TEST_ASSERT_FALSE(effectiveGrindWeightMode(false, false, false)); // no grinder: unchanged
    TEST_ASSERT_TRUE(effectiveGrindWeightMode(true, false, false));
    TEST_ASSERT_EQUAL(GrindRoute::GRIND_BY_WEIGHT,
                      chooseGrindRoute(effectiveGrindWeightMode(false, true, false), true, false));
}

static void test_connect_switches_to_weight_only_on_the_edge() {
    TEST_ASSERT_TRUE(shouldDefaultToWeightMode(false, true, false));  // connect while on time
    TEST_ASSERT_FALSE(shouldDefaultToWeightMode(false, true, true));  // already weight: no write
    TEST_ASSERT_FALSE(shouldDefaultToWeightMode(true, true, false));  // stays connected: the user's time choice stands
    TEST_ASSERT_FALSE(shouldDefaultToWeightMode(true, false, false)); // disconnect: no action
    TEST_ASSERT_FALSE(shouldDefaultToWeightMode(false, false, false));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_time_mode_always_runs_the_relay);
    RUN_TEST(test_weight_mode_without_a_grinder_is_unchanged);
    RUN_TEST(test_grind_by_weight_wins_over_a_scale);
    RUN_TEST(test_weight_option_needs_a_grinder_or_a_scale);
    RUN_TEST(test_target_range_uses_tenths_like_the_driver);
    RUN_TEST(test_profile_dose_becomes_the_grind_target_only_for_a_capable_grinder);
    RUN_TEST(test_start_is_not_sent_into_a_running_grind_or_a_blocked_grinder);
    RUN_TEST(test_normal_grind_runs_lead_in_grinding_and_ends_with_the_result);
    RUN_TEST(test_missing_result_does_not_hold_the_process_for_ever);
    RUN_TEST(test_a_result_from_an_earlier_grind_is_not_ours);
    RUN_TEST(test_a_fast_grind_that_was_missed_between_reports_ends_by_its_result);
    RUN_TEST(test_refused_start_ends_cleanly_without_a_stop);
    RUN_TEST(test_unanswered_start_ends_and_asks_for_a_stop);
    RUN_TEST(test_start_that_never_shows_activity_times_out_with_a_stop);
    RUN_TEST(test_start_wait_survives_the_millis_wrap);
    RUN_TEST(test_link_loss_ends_the_grind_in_lead_in_and_while_grinding);
    RUN_TEST(test_user_stop_ends_at_once_and_is_final);
    RUN_TEST(test_stop_during_lead_in_before_any_grinding);
    RUN_TEST(test_invalid_weight_keeps_the_last_reading);
    RUN_TEST(test_relay_availability_matches_the_grind_tab_rule);
    RUN_TEST(test_connect_switches_to_weight_only_on_the_edge);
    RUN_TEST(test_a_grinder_without_a_relay_forces_the_weight_mode);
    return UNITY_END();
}
