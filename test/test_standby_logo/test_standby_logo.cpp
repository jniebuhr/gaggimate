#include <display/core/StandbyLogo.h>
#include <unity.h>

using namespace standby_logo;

void setUp() {
    // The header checks are stateless, so there is nothing to prepare.
}
void tearDown() {
    // Nothing to clean up either.
}

static constexpr uint32_t header(uint32_t w, uint32_t h, uint32_t cf = COLOR_FORMAT) { return cf | (w << 10) | (h << 21); }

void test_accepts_logos_up_to_the_maximum() {
    TEST_ASSERT_TRUE(isValid(header(1, 1), HEADER_BYTES + 1));
    TEST_ASSERT_TRUE(isValid(header(392, 53), HEADER_BYTES + 392 * 53));
    TEST_ASSERT_TRUE(isValid(header(MAX_WIDTH, MAX_HEIGHT), MAX_FILE_BYTES));
}

void test_rejects_bad_dimensions() {
    TEST_ASSERT_FALSE(isValid(header(0, 10), HEADER_BYTES));
    TEST_ASSERT_FALSE(isValid(header(10, 0), HEADER_BYTES));
    TEST_ASSERT_FALSE(isValid(header(MAX_WIDTH + 1, 1), HEADER_BYTES + MAX_WIDTH + 1));
    TEST_ASSERT_FALSE(isValid(header(1, MAX_HEIGHT + 1), HEADER_BYTES + MAX_HEIGHT + 1));
}

void test_rejects_a_size_that_does_not_match_the_header() {
    TEST_ASSERT_FALSE(isValid(header(10, 10), HEADER_BYTES + 99));
    TEST_ASSERT_FALSE(isValid(header(10, 10), HEADER_BYTES + 101));
}

void test_rejects_other_formats_and_reserved_bits() {
    TEST_ASSERT_FALSE(isValid(0, 0));
    TEST_ASSERT_FALSE(isValid(header(10, 10, 4), HEADER_BYTES + 100));
    TEST_ASSERT_FALSE(isValid(header(10, 10) | (1 << 8), HEADER_BYTES + 100));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_accepts_logos_up_to_the_maximum);
    RUN_TEST(test_rejects_bad_dimensions);
    RUN_TEST(test_rejects_a_size_that_does_not_match_the_header);
    RUN_TEST(test_rejects_other_formats_and_reserved_bits);
    return UNITY_END();
}
