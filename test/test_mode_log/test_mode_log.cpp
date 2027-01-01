#include <display/core/ModeLog.h>
#include <unity.h>

void setUp() { /* no shared fixture state */ }
void tearDown() { /* no shared fixture state */ }

static void test_newest_first() {
    ModeLog log;
    log.add({1, 0, 1, {ModeSource::BUTTON}});
    log.add({2, 1, 2, {ModeSource::WEB, 0x0100A8C0}});
    const auto changes = log.get();
    TEST_ASSERT_EQUAL(2, changes.size());
    TEST_ASSERT_EQUAL_STRING("web", modeSourceKey(changes[0].origin.source));
    TEST_ASSERT_EQUAL_HEX32(0x0100A8C0, changes[0].origin.ip);
    TEST_ASSERT_EQUAL_STRING("button", modeSourceKey(changes[1].origin.source));
}

static void test_drops_the_oldest() {
    ModeLog log;
    for (size_t i = 1; i <= ModeLog::MAX_ENTRIES + 5; i++)
        log.add({static_cast<time_t>(i), 0, 1, {}});
    const auto changes = log.get();
    TEST_ASSERT_EQUAL(ModeLog::MAX_ENTRIES, changes.size());
    TEST_ASSERT_EQUAL(ModeLog::MAX_ENTRIES + 5, changes.front().time);
    TEST_ASSERT_EQUAL(6, changes.back().time);
}

static void test_last_source_has_a_key() { TEST_ASSERT_EQUAL_STRING("grinder", modeSourceKey(ModeSource::GRINDER)); }

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_newest_first);
    RUN_TEST(test_drops_the_oldest);
    RUN_TEST(test_last_source_has_a_key);
    return UNITY_END();
}
