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

static void test_target_cannot_be_overwritten_or_replayed() {
    OtaRequests requests;
    TEST_ASSERT_FALSE(requests.start(Target::None));
    for (auto target : {Target::Controller, Target::Display, Target::Both}) {
        TEST_ASSERT_TRUE(requests.start(target));
        TEST_ASSERT_FALSE(requests.start(Target::Both));
        TEST_ASSERT_TRUE(requests.take(true).target == target);
        TEST_ASSERT_FALSE(requests.start(Target::Display));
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
    TEST_ASSERT_FALSE(requests.start(Target::Both));
    TEST_ASSERT_TRUE(requests.take(true).channel == Channel::Nightly);
    TEST_ASSERT_FALSE(requests.start(Target::Both));
    requests.finish();
    TEST_ASSERT_TRUE(requests.start(Target::Display));
    requests.settings(Channel::Latest);
    auto job = requests.take(true);
    TEST_ASSERT_TRUE(job.target == Target::Display);
    TEST_ASSERT_TRUE(job.channel == Channel::Unchanged);
    TEST_ASSERT_TRUE(job.status);
}

static void test_busy_machine_does_not_flash_later() {
    OtaRequests requests;
    TEST_ASSERT_TRUE(requests.start(Target::Both));
    const auto busy = requests.take(false);
    TEST_ASSERT_TRUE(busy.target == Target::None);
    TEST_ASSERT_TRUE(busy.status);
    TEST_ASSERT_TRUE(requests.take(true).target == Target::None);
    TEST_ASSERT_TRUE(requests.start(Target::Controller));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_target_cannot_be_overwritten_or_replayed);
    RUN_TEST(test_channel_waits_for_idle_and_blocks_start_until_checked);
    RUN_TEST(test_busy_machine_does_not_flash_later);
    return UNITY_END();
}
