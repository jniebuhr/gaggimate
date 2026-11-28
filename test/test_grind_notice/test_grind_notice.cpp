// Unit tests: the short texts for refused grind-by-weight starts and grinder faults (display/core/GrindNotice.h).
// Host-side, no ESP32 runtime - pio test -e native -f test_grind_notice.

#include <unity.h>

#include <display/core/GrindNotice.h>
#include <string>
#include <vector>

void setUp() {}
void tearDown() {}

using Tracker = GbwGrindTracker;

static GrindProgress progressWith(const char *devState) {
    GrindProgress p;
    p.devState = devState;
    return p;
}

static std::string refusal(const char *code, const char *devState = "") { return grindRefusalNotice(code, progressWith(devState)); }

static GrindProgress grinderState(GrinderState state, bool leadIn = false) {
    GrindProgress p;
    p.state = state;
    p.leadIn = leadIn;
    p.weightValid = true;
    p.weight = 5.0f;
    return p;
}

static GrindProgress withResult(GrindProgress p, uint32_t seq, const std::string &code) {
    p.hasResult = true;
    p.result.seq = seq;
    p.result.code = code;
    p.result.finalWeight = 18.0f;
    p.result.target = 18.0f;
    return p;
}

// Every text the table can produce, to check the length rule over all of them.
static std::vector<std::string> allTexts() {
    std::vector<std::string> texts;
    for (const char *code : {"NOT_READY", "OUT_OF_RANGE", "BUSY", "UI_BUSY", "COMMAND_IN_FLIGHT", "UPDATING", "MOTOR_DISABLED",
                             "LOAD_CELL_NOT_CONNECTED", "LOAD_CELL_NO_DATA", "LOAD_CELL_RATE_INVALID", "TIMEOUT", "SEND_FAILED",
                             "NOT_CONNECTED", "MALFORMED_JSON", ""}) {
        for (const char *dev : {"", "DONE", "SETTING", "WARNING"}) {
            texts.push_back(refusal(code, dev));
        }
    }
    Tracker link(18.0f, 0, 0);
    link.update(10, false, GrindProgress());
    texts.push_back(grindEndNotice(link, GrindProgress()));
    for (const char *code : {"STOPPED", "TIMEOUT", "ERR_STALLED", "ERR_NO_FLOW", "ERR_SENSOR", "ERR_TARE", "ERR_MOTOR",
                             "ERR_NEG_WEIGHT", "UPDATE", "ERR_FUTURE"}) {
        Tracker t(18.0f, 0, 0);
        t.update(10, true, grinderState(GrinderState::GRINDING));
        t.update(20, true, withResult(grinderState(GrinderState::IDLE), 1, code));
        texts.push_back(grindEndNotice(t, GrindProgress()));
    }
    Tracker cancelled(18.0f, 0, 0);
    cancelled.update(10, true, grinderState(GrinderState::BUSY, true));
    cancelled.update(20, true, grinderState(GrinderState::IDLE));
    texts.push_back(grindEndNotice(cancelled, GrindProgress()));
    return texts;
}

// --- refusals ------------------------------------------------------------------------------------------------------

static void test_each_refusal_row_has_its_text() {
    TEST_ASSERT_EQUAL_STRING("Target outside GBW range", refusal("OUT_OF_RANGE").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW busy, try again", refusal("BUSY").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW busy, try again", refusal("UI_BUSY").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW start pending", refusal("COMMAND_IN_FLIGHT").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW is updating", refusal("UPDATING").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW motor disabled", refusal("MOTOR_DISABLED").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW load cell missing", refusal("LOAD_CELL_NOT_CONNECTED").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW load cell no data", refusal("LOAD_CELL_NO_DATA").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW load cell fault", refusal("LOAD_CELL_RATE_INVALID").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW did not answer", refusal("TIMEOUT").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW did not answer", refusal("SEND_FAILED").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW not connected", refusal("NOT_CONNECTED").c_str());
}

static void test_not_ready_is_refined_by_the_grinder_state() {
    TEST_ASSERT_EQUAL_STRING("GBW result screen, close it", refusal("NOT_READY", "DONE").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW is in a menu", refusal("NOT_READY", "SETTING").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW motor fault, restart", refusal("NOT_READY", "WARNING").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW not ready", refusal("NOT_READY", "UNKNOWN").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW not ready", refusal("NOT_READY", "").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW not ready", refusal("NOT_READY", "IDLE").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW not ready", refusal("NOT_READY", "done").c_str()); // exact match only
    // The grinder state only refines NOT_READY.
    TEST_ASSERT_EQUAL_STRING("GBW busy, try again", refusal("BUSY", "DONE").c_str());
}

static void test_other_refusals_give_the_generic_text() {
    for (const char *code : {"MALFORMED_JSON", "INVALID_PARAM", "UNKNOWN_OP", "STORE_FAILED", "EDIT_IN_PROGRESS", "RATE_LIMITED"}) {
        TEST_ASSERT_EQUAL_STRING_MESSAGE("GBW fault, unknown reason", refusal(code).c_str(), code);
    }
}

static void test_hostile_and_unknown_codes_are_never_echoed() {
    const std::string longCode(500, 'A');
    const std::vector<std::string> hostile = {"",
                                              "<script>alert(1)</script>",
                                              "{\"a\":\"b\"}",
                                              "not_ready",
                                              "Busy",
                                              "NOT_READY ",
                                              "BUSY\n",
                                              "%s%n",
                                              longCode,
                                              std::string("BUSY\0X", 6),
                                              "FUTURE_CODE"};
    for (const std::string &code : hostile) {
        for (const char *dev : {"", "DONE", "<b>x</b>"}) {
            const std::string text = grindRefusalNotice(code, progressWith(dev));
            TEST_ASSERT_EQUAL_STRING("GBW fault, unknown reason", text.c_str());
        }
    }
    // A hostile devState never reaches the text either.
    const std::string text = refusal("NOT_READY", "<script>");
    TEST_ASSERT_EQUAL_STRING("GBW not ready", text.c_str());
    TEST_ASSERT_TRUE(text.find('<') == std::string::npos);
}

// --- end of a grind ------------------------------------------------------------------------------------------------

static void test_link_lost_during_the_start_and_the_grind() {
    Tracker early(18.0f, 0, 0);
    early.update(100, false, GrindProgress());
    TEST_ASSERT_TRUE(early.endReason() == Tracker::End::LINK_LOST);
    TEST_ASSERT_EQUAL_STRING("GBW link lost", grindEndNotice(early, GrindProgress()).c_str());

    Tracker grinding(18.0f, 0, 0);
    grinding.update(10, true, grinderState(GrinderState::GRINDING));
    grinding.update(20, false, GrindProgress());
    TEST_ASSERT_EQUAL_STRING("GBW link lost", grindEndNotice(grinding, GrindProgress()).c_str());
}

static void test_start_that_never_shows_activity_says_no_answer() {
    Tracker t(18.0f, 0, 0);
    t.update(Tracker::START_WAIT_MS, true, grinderState(GrinderState::IDLE));
    TEST_ASSERT_TRUE(t.endReason() == Tracker::End::START_TIMEOUT);
    TEST_ASSERT_EQUAL_STRING("GBW did not answer", grindEndNotice(t, GrindProgress()).c_str());
}

static void test_a_refused_start_uses_the_refusal_table() {
    Tracker t(18.0f, 0, 0);
    GrindProgress p = progressWith("DONE");
    p.startError = "NOT_READY";
    t.update(10, true, p);
    TEST_ASSERT_TRUE(t.endReason() == Tracker::End::START_REFUSED);
    TEST_ASSERT_EQUAL_STRING("GBW result screen, close it", grindEndNotice(t, p).c_str());

    Tracker lost(18.0f, 0, 0);
    GrindProgress timeout;
    timeout.startError = "TIMEOUT";
    lost.update(10, true, timeout);
    TEST_ASSERT_EQUAL_STRING("GBW did not answer", grindEndNotice(lost, timeout).c_str());

    Tracker hostile(18.0f, 0, 0);
    GrindProgress bad;
    bad.startError = "<img src=x>";
    hostile.update(10, true, bad);
    TEST_ASSERT_EQUAL_STRING("GBW fault, unknown reason", grindEndNotice(hostile, bad).c_str());
}

static void test_lead_in_cancelled_on_the_grinder() {
    Tracker t(18.0f, 0, 0);
    t.update(10, true, grinderState(GrinderState::BUSY, true));
    TEST_ASSERT_FALSE(t.grindingSeen());
    t.update(20, true, grinderState(GrinderState::IDLE));
    TEST_ASSERT_TRUE(t.endReason() == Tracker::End::DONE);
    TEST_ASSERT_FALSE(t.hasResult());
    TEST_ASSERT_EQUAL_STRING("GBW start cancelled", grindEndNotice(t, GrindProgress()).c_str());
}

static void test_a_grind_seen_without_a_result_gives_no_notice() {
    Tracker t(18.0f, 0, 0);
    t.update(10, true, grinderState(GrinderState::GRINDING));
    t.update(20, true, grinderState(GrinderState::IDLE));
    TEST_ASSERT_TRUE(t.endReason() == Tracker::End::DONE);
    TEST_ASSERT_TRUE(t.grindingSeen());
    TEST_ASSERT_EQUAL_STRING("", grindEndNotice(t, GrindProgress()).c_str());
}

static std::string endedWith(const char *code) {
    Tracker t(18.0f, 0, 0);
    t.update(10, true, grinderState(GrinderState::BUSY, true));
    t.update(20, true, grinderState(GrinderState::GRINDING));
    t.update(30, true, withResult(grinderState(GrinderState::IDLE), 1, code));
    return grindEndNotice(t, GrindProgress());
}

static void test_each_result_code_has_its_text() {
    TEST_ASSERT_EQUAL_STRING("Grind stopped on GBW", endedWith("STOPPED").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW grind timed out", endedWith("TIMEOUT").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW motor stalled", endedWith("ERR_STALLED").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW no flow, check beans", endedWith("ERR_NO_FLOW").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW scale error", endedWith("ERR_SENSOR").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW tare failed", endedWith("ERR_TARE").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW motor fault", endedWith("ERR_MOTOR").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW negative weight", endedWith("ERR_NEG_WEIGHT").c_str());
    TEST_ASSERT_EQUAL_STRING("GBW update started", endedWith("UPDATE").c_str());
}

static void test_other_and_hostile_result_codes_give_the_generic_text() {
    for (const std::string &code : std::vector<std::string>{"ERR_FUTURE", "ERR_", "", "ok", "<b>x</b>", std::string(500, 'E')}) {
        const std::string text = endedWith(code.c_str());
        TEST_ASSERT_EQUAL_STRING_MESSAGE("GBW fault, unknown reason", text.c_str(), code.substr(0, 20).c_str());
    }
}

static void test_normal_results_and_a_user_stop_give_no_notice() {
    TEST_ASSERT_EQUAL_STRING("", endedWith("OK").c_str());
    TEST_ASSERT_EQUAL_STRING("", endedWith("OVERSHOOT").c_str());
    TEST_ASSERT_EQUAL_STRING("", endedWith("MAX_PULSES").c_str());

    Tracker stopped(18.0f, 0, 0);
    stopped.update(10, true, grinderState(GrinderState::GRINDING));
    stopped.stop(20);
    TEST_ASSERT_TRUE(stopped.endReason() == Tracker::End::STOPPED);
    TEST_ASSERT_EQUAL_STRING("", grindEndNotice(stopped, GrindProgress()).c_str());
    // Even if the grinder's STOPPED result arrives afterwards: GaggiMate ordered it.
    stopped.update(30, true, withResult(grinderState(GrinderState::IDLE), 1, "STOPPED"));
    TEST_ASSERT_EQUAL_STRING("", grindEndNotice(stopped, GrindProgress()).c_str());

    Tracker stoppedInLeadIn(18.0f, 0, 0);
    stoppedInLeadIn.stop(5);
    TEST_ASSERT_EQUAL_STRING("", grindEndNotice(stoppedInLeadIn, GrindProgress()).c_str());
}

static void test_a_tracker_still_running_gives_no_notice() {
    Tracker t(18.0f, 0, 0);
    TEST_ASSERT_EQUAL_STRING("", grindEndNotice(t, GrindProgress()).c_str());
    t.update(10, true, grinderState(GrinderState::GRINDING));
    TEST_ASSERT_EQUAL_STRING("", grindEndNotice(t, GrindProgress()).c_str());
}

static void test_a_result_of_an_earlier_grind_is_not_ours() {
    Tracker t(18.0f, 4, 0);
    t.update(10, true, withResult(grinderState(GrinderState::GRINDING), 4, "ERR_MOTOR"));
    t.update(20, true, withResult(grinderState(GrinderState::IDLE), 4, "ERR_MOTOR"));
    TEST_ASSERT_FALSE(t.hasResult());
    TEST_ASSERT_EQUAL_STRING("", grindEndNotice(t, GrindProgress()).c_str());
}

// --- tracker and limits --------------------------------------------------------------------------------------------

static void test_grinding_seen_only_after_grinding() {
    Tracker t(18.0f, 0, 0);
    TEST_ASSERT_FALSE(t.grindingSeen());
    t.update(10, true, grinderState(GrinderState::IDLE));
    TEST_ASSERT_FALSE(t.grindingSeen());
    t.update(20, true, grinderState(GrinderState::BUSY, true));
    TEST_ASSERT_FALSE(t.grindingSeen()); // the lead-in alone does not count
    t.update(30, true, grinderState(GrinderState::GRINDING));
    TEST_ASSERT_TRUE(t.grindingSeen());
    t.update(40, true, grinderState(GrinderState::IDLE));
    TEST_ASSERT_TRUE(t.grindingSeen()); // stays set after the end

    Tracker refused(18.0f, 0, 0);
    GrindProgress p;
    p.startError = "BUSY";
    refused.update(10, true, p);
    TEST_ASSERT_FALSE(refused.grindingSeen());
}

static void test_every_text_is_short_and_from_the_table() {
    const std::vector<std::string> texts = allTexts();
    TEST_ASSERT_TRUE(texts.size() > 60);
    for (const std::string &text : texts) {
        TEST_ASSERT_FALSE(text.empty());
        TEST_ASSERT_TRUE_MESSAGE(text.size() <= GRIND_NOTICE_MAX_CHARS, text.c_str());
        TEST_ASSERT_TRUE_MESSAGE(text.rfind("GBW", 0) == 0 || text == "Target outside GBW range" || text == "Grind stopped on GBW",
                                 text.c_str());
    }
    TEST_ASSERT_EQUAL_UINT32(3000, GRIND_NOTICE_MS);
    // The 24-character rule of the spec: only these two approved texts are longer.
    size_t longer = 0;
    for (const std::string &text : texts) {
        if (text.size() > 24) {
            TEST_ASSERT_TRUE_MESSAGE(text == "GBW fault, unknown reason" || text == "GBW result screen, close it", text.c_str());
            longer++;
        }
    }
    TEST_ASSERT_TRUE(longer > 0);
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_each_refusal_row_has_its_text);
    RUN_TEST(test_not_ready_is_refined_by_the_grinder_state);
    RUN_TEST(test_other_refusals_give_the_generic_text);
    RUN_TEST(test_hostile_and_unknown_codes_are_never_echoed);
    RUN_TEST(test_link_lost_during_the_start_and_the_grind);
    RUN_TEST(test_start_that_never_shows_activity_says_no_answer);
    RUN_TEST(test_a_refused_start_uses_the_refusal_table);
    RUN_TEST(test_lead_in_cancelled_on_the_grinder);
    RUN_TEST(test_a_grind_seen_without_a_result_gives_no_notice);
    RUN_TEST(test_each_result_code_has_its_text);
    RUN_TEST(test_other_and_hostile_result_codes_give_the_generic_text);
    RUN_TEST(test_normal_results_and_a_user_stop_give_no_notice);
    RUN_TEST(test_a_tracker_still_running_gives_no_notice);
    RUN_TEST(test_a_result_of_an_earlier_grind_is_not_ours);
    RUN_TEST(test_grinding_seen_only_after_grinding);
    RUN_TEST(test_every_text_is_short_and_from_the_table);
    return UNITY_END();
}
