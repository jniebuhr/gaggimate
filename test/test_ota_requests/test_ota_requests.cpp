#include <ReleaseVersion.h>
#include <display/plugins/OtaRequests.h>
#include <initializer_list>
#include <unity.h>

using Target = OtaRequests::Target;
using Channel = OtaRequests::Channel;

void setUp() {
    // Each test constructs its own request queue.
}
void tearDown() {
    // The local queue is destroyed when the test returns.
}

static void test_release_versions() {
    for (const char *version : {"v0.0.0", "v1.10.0", "v1.10.0-25-ga224bdb7", "v1.11.0-rc1"})
        TEST_ASSERT_TRUE_MESSAGE(ota::validReleaseVersion(version), version);
    for (const char *version : {"", "v", "v1", "1.2.3", "v1..3", "v1.2.", "v1.11.invalid", "v1.2.3junk", "v1a.2.3", "v1.2b.3",
                                "v1.02.3", "v1.2.3.4", "v1.2.3-", "v1.2.3-rc/1", "v2147483648.0.0", "v1.2.3-2147483648"})
        TEST_ASSERT_FALSE_MESSAGE(ota::validReleaseVersion(version), version);
}

static void test_deferred_channel_stays_pending_across_status_queries() {
    OtaRequests requests;
    TEST_ASSERT_FALSE(requests.channelPending());
    requests.settings(Channel::Nightly);
    TEST_ASSERT_TRUE(requests.take(false).status);
    TEST_ASSERT_TRUE(requests.channelPending());
    requests.settings(Channel::Unchanged);
    TEST_ASSERT_TRUE(requests.take(false).status);
    TEST_ASSERT_TRUE(requests.channelPending());
    TEST_ASSERT_TRUE(requests.take(true).channel == Channel::Nightly);
    TEST_ASSERT_TRUE(requests.channelPending());
    requests.settings(Channel::Latest);
    requests.finish();
    TEST_ASSERT_TRUE(requests.channelPending());
    TEST_ASSERT_TRUE(requests.take(true).channel == Channel::Latest);
    requests.finish();
    TEST_ASSERT_FALSE(requests.channelPending());
}

static void test_target_cannot_be_overwritten_or_replayed() {
    OtaRequests requests;
    TEST_ASSERT_FALSE(requests.start(Target::None, true));
    for (auto target : {Target::Controller, Target::Display, Target::Both}) {
        TEST_ASSERT_TRUE(requests.start(target, true));
        TEST_ASSERT_FALSE(requests.start(Target::Both, true));
        TEST_ASSERT_TRUE(requests.take(true).target == target);
        TEST_ASSERT_FALSE(requests.start(Target::Display, true));
        TEST_ASSERT_TRUE(requests.take(true).target == Target::None);
        requests.finish();
    }
}

static void test_channel_waits_for_idle_and_blocks_start_until_checked() {
    OtaRequests requests;
    requests.settings(Channel::Nightly);
    requests.settings(Channel::Unchanged);
    auto busy = requests.take(false);
    TEST_ASSERT_TRUE(busy.status);
    TEST_ASSERT_TRUE(busy.channel == Channel::Unchanged);
    TEST_ASSERT_FALSE(requests.start(Target::Both, true));
    TEST_ASSERT_TRUE(requests.take(true).channel == Channel::Nightly);
    TEST_ASSERT_FALSE(requests.start(Target::Both, true));
    requests.finish();
    TEST_ASSERT_TRUE(requests.start(Target::Display, true));
    TEST_ASSERT_FALSE(requests.settings(Channel::Latest));
    TEST_ASSERT_TRUE(requests.settings(Channel::Unchanged));
    auto job = requests.take(true);
    TEST_ASSERT_TRUE(job.target == Target::Display);
    TEST_ASSERT_TRUE(job.channel == Channel::Unchanged);
    TEST_ASSERT_TRUE(job.status);
    TEST_ASSERT_FALSE(requests.settings(Channel::Nightly));
    requests.finish();
    TEST_ASSERT_TRUE(requests.settings(Channel::Latest));
    TEST_ASSERT_TRUE(requests.take(true).channel == Channel::Latest);
}

static void test_busy_machine_does_not_flash_later() {
    OtaRequests requests;
    TEST_ASSERT_FALSE(requests.start(Target::Both, false));
    const auto idle = requests.take(true);
    TEST_ASSERT_TRUE(idle.target == Target::None);
    TEST_ASSERT_TRUE(idle.status);

    TEST_ASSERT_TRUE(requests.start(Target::Both, true));
    const auto busy = requests.take(false);
    TEST_ASSERT_TRUE(busy.target == Target::None);
    TEST_ASSERT_TRUE(busy.status);
    TEST_ASSERT_TRUE(requests.take(true).target == Target::None);
    TEST_ASSERT_TRUE(requests.start(Target::Controller, true));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_release_versions);
    RUN_TEST(test_deferred_channel_stays_pending_across_status_queries);
    RUN_TEST(test_target_cannot_be_overwritten_or_replayed);
    RUN_TEST(test_channel_waits_for_idle_and_blocks_start_until_checked);
    RUN_TEST(test_busy_machine_does_not_flash_later);
    return UNITY_END();
}
