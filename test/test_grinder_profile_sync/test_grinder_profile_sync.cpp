// Unit tests: which profile settings are pushed to a connected grinder (BluetoothDevicesPlugin::syncGrinderProfile).
// Host-side, no ESP32 runtime - pio test -e native -f test_grinder_profile_sync.

#include <unity.h>

#include "GrinderProfileSync.h"

void setUp() {}
void tearDown() {}

static GrinderSettings settings(float dose, float grindSize = -1.0f, int rpm = -1, int feedRpm = -1) {
    GrinderSettings s;
    s.dose = dose;
    s.grindSize = grindSize;
    s.rpm = rpm;
    s.feedRpm = feedRpm;
    s.label = "profile";
    return s;
}

static void test_dose_only_is_sent_when_the_grinder_takes_a_dose() {
    TEST_ASSERT_TRUE(shouldSyncGrinderSettings(settings(18.0f), GrinderSettings{}, false, true));
}

static void test_dose_only_is_skipped_for_a_grinder_without_dose_support() {
    // Motto 80: exactly as before the dose became a value of its own.
    TEST_ASSERT_FALSE(shouldSyncGrinderSettings(settings(18.0f), GrinderSettings{}, false, false));
    TEST_ASSERT_FALSE(shouldSyncGrinderSettings(settings(18.0f), GrinderSettings{}, true, false));
}

static void test_size_or_rpm_is_sent_for_every_grinder() {
    TEST_ASSERT_TRUE(shouldSyncGrinderSettings(settings(-1.0f, 14.5f), GrinderSettings{}, false, false));
    TEST_ASSERT_TRUE(shouldSyncGrinderSettings(settings(20.0f, 15.0f, 600), GrinderSettings{}, false, true));
    TEST_ASSERT_TRUE(shouldSyncGrinderSettings(settings(-1.0f, -1.0f, -1, 40), GrinderSettings{}, false, false));
    TEST_ASSERT_TRUE(shouldSyncGrinderSettings(settings(-1.0f, -1.0f, 600), GrinderSettings{}, false, true));
}

static void test_profile_without_dose_or_grinder_values_is_skipped() {
    TEST_ASSERT_FALSE(shouldSyncGrinderSettings(settings(-1.0f), GrinderSettings{}, true, true));
    TEST_ASSERT_FALSE(shouldSyncGrinderSettings(settings(0.0f), GrinderSettings{}, true, true));
}

static void test_unchanged_settings_are_only_resent_when_forced() {
    const GrinderSettings sent = settings(18.0f, 15.0f, 600);
    TEST_ASSERT_FALSE(shouldSyncGrinderSettings(settings(18.0f, 15.0f, 600), sent, false, true));
    TEST_ASSERT_TRUE(shouldSyncGrinderSettings(settings(18.0f, 15.0f, 600), sent, true, true));
    TEST_ASSERT_TRUE(shouldSyncGrinderSettings(settings(19.0f, 15.0f, 600), sent, false, true));
}

static void test_clearing_size_and_rpm_still_sends_the_dose() {
    // Dose-only after dose+size+rpm: a change the grinder has to see, so it clears the fields it no longer has.
    const GrinderSettings sent = settings(20.0f, 15.0f, 600);
    TEST_ASSERT_TRUE(shouldSyncGrinderSettings(settings(20.0f), sent, false, true));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_dose_only_is_sent_when_the_grinder_takes_a_dose);
    RUN_TEST(test_dose_only_is_skipped_for_a_grinder_without_dose_support);
    RUN_TEST(test_size_or_rpm_is_sent_for_every_grinder);
    RUN_TEST(test_profile_without_dose_or_grinder_values_is_skipped);
    RUN_TEST(test_unchanged_settings_are_only_resent_when_forced);
    RUN_TEST(test_clearing_size_and_rpm_still_sends_the_dose);
    return UNITY_END();
}
