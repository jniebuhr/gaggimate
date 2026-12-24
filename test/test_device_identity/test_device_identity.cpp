#include <display/core/DeviceIdentity.h>
#include <optional>
#include <string>
#include <unity.h>

using Result = DeviceIdentity::ReadResult;
static std::optional<std::string> stored;
static int writes;
static uint32_t word;

void setUp() {
    stored.reset();
    writes = 0;
    word = 0xffffffff;
}
void tearDown() {}

static Result readId(char *out, size_t capacity) {
    if (!stored)
        return Result::Missing;
    if (stored->size() >= capacity)
        return Result::Error;
    std::memcpy(out, stored->c_str(), stored->size() + 1);
    return Result::Found;
}
static bool saveId(const char *id) {
    stored = id;
    ++writes;
    return true;
}
static uint32_t randomWord() { return word; }

static void test_first_boot_and_restart() {
    DeviceIdentity first, reboot;
    TEST_ASSERT_TRUE(first.load(readId, saveId, randomWord));
    TEST_ASSERT_EQUAL_STRING("ffffffff-ffff-4fff-bfff-ffffffffffff", first.get());
    word = 0;
    TEST_ASSERT_TRUE(reboot.load(readId, saveId, randomWord));
    TEST_ASSERT_EQUAL_STRING(first.get(), reboot.get());
    TEST_ASSERT_EQUAL_INT(1, writes);
}

static void test_existing_identity_loads_without_radio() {
    DeviceIdentity device;
    stored = "550e8400-e29b-41d4-a716-446655440000";
    TEST_ASSERT_TRUE(device.load(readId, saveId, randomWord, false));
    TEST_ASSERT_EQUAL_STRING(stored->c_str(), device.get());
    TEST_ASSERT_EQUAL_INT(0, writes);
}

static void test_missing_identity_waits_for_radio() {
    DeviceIdentity device;
    unsigned calls = 0;
    auto random = [&calls]() { return ++calls; };
    TEST_ASSERT_FALSE(device.load(readId, saveId, random, false));
    TEST_ASSERT_NULL(device.get());
    TEST_ASSERT_EQUAL_UINT(0, calls);
    TEST_ASSERT_EQUAL_INT(0, writes);
    TEST_ASSERT_TRUE(device.load(readId, saveId, random, true));
    TEST_ASSERT_EQUAL_INT(1, writes);
}

static void test_reset_and_cached_identity() {
    DeviceIdentity first, reset;
    TEST_ASSERT_TRUE(first.load(readId, saveId, randomWord));
    stored.reset();
    word = 0;
    TEST_ASSERT_TRUE(first.load(readId, saveId, randomWord));
    TEST_ASSERT_FALSE(stored.has_value());
    TEST_ASSERT_TRUE(reset.load(readId, saveId, randomWord));
    TEST_ASSERT_EQUAL_STRING("00000000-0000-4000-8000-000000000000", reset.get());
    TEST_ASSERT_EQUAL_INT(2, writes);
}

static void test_corruption_is_not_overwritten() {
    for (const char *bad : {"", "ffffffff-ffff-4fff-bfff-fffffffffff", "ffffffff-ffff-4fff-bfff-fffffffffffff", "short",
                            "ffffffff-ffff-1fff-bfff-ffffffffffff", "ffffffff-ffff-4fff-ffff-ffffffffffff",
                            "ffffffff-ffff-4fff-bfff-fffffffffffg", "ffffffff_ffff-4fff-bfff-ffffffffffff"}) {
        DeviceIdentity device;
        stored = bad;
        TEST_ASSERT_FALSE(device.load(readId, saveId, randomWord));
        TEST_ASSERT_NULL(device.get());
    }
    TEST_ASSERT_EQUAL_INT(0, writes);
}

static void test_storage_errors_do_not_publish_id() {
    DeviceIdentity device;
    TEST_ASSERT_FALSE(device.load([](char *, size_t) { return Result::Error; }, saveId, randomWord));
    TEST_ASSERT_EQUAL_INT(0, writes);
    TEST_ASSERT_NULL(device.get());
    TEST_ASSERT_FALSE(device.load(readId, [](const char *) { return false; }, randomWord));
    TEST_ASSERT_NULL(device.get());
}

static void test_variant_bits_and_independent_devices() {
    for (unsigned variant = 0; variant < 4; ++variant) {
        stored.reset();
        DeviceIdentity device;
        word = variant * 0x10101010u;
        TEST_ASSERT_TRUE(device.load(readId, saveId, randomWord));
        TEST_ASSERT_EQUAL_CHAR("89ab"[variant], device.get()[19]);
        DeviceIdentity reboot;
        TEST_ASSERT_TRUE(reboot.load(readId, saveId, randomWord));
        TEST_ASSERT_EQUAL_STRING(device.get(), reboot.get());
    }
    TEST_ASSERT_EQUAL_INT(4, writes);
}

static void test_all_random_words_are_used() {
    DeviceIdentity device;
    uint32_t next = 0;
    TEST_ASSERT_TRUE(device.load(readId, saveId, [&next]() { return ++next * 0x11111111u; }));
    TEST_ASSERT_EQUAL_STRING("11111111-2222-4222-b333-333344444444", device.get());
    TEST_ASSERT_EQUAL_UINT32(4, next);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_first_boot_and_restart);
    RUN_TEST(test_existing_identity_loads_without_radio);
    RUN_TEST(test_missing_identity_waits_for_radio);
    RUN_TEST(test_reset_and_cached_identity);
    RUN_TEST(test_corruption_is_not_overwritten);
    RUN_TEST(test_storage_errors_do_not_publish_id);
    RUN_TEST(test_variant_bits_and_independent_devices);
    RUN_TEST(test_all_random_words_are_used);
    return UNITY_END();
}
