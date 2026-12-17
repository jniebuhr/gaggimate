// Unit tests: paging and tile order of the 2x2 profile selector grid.
// Host-side, no ESP32/Arduino runtime — pio test -e native -f test_profile_grid.

#include <unity.h>
#include <display/core/ProfileGrid.h>
#include <string>

using namespace profile_grid;

void setUp() { /* no shared fixture state */ }
void tearDown() { /* no shared fixture state */ }

void test_page_count() {
    TEST_ASSERT_EQUAL_INT(0, pageCount(0));
    TEST_ASSERT_EQUAL_INT(1, pageCount(1));
    TEST_ASSERT_EQUAL_INT(1, pageCount(4));
    TEST_ASSERT_EQUAL_INT(2, pageCount(5));
    TEST_ASSERT_EQUAL_INT(2, pageCount(8));
    TEST_ASSERT_EQUAL_INT(3, pageCount(9));
    TEST_ASSERT_EQUAL_INT(9, pageCount(33));
}

void test_tiles_on_a_partial_last_page_are_empty() {
    TEST_ASSERT_EQUAL_INT(4, profileIndexForTile(1, 0, 5));
    TEST_ASSERT_EQUAL_INT(-1, profileIndexForTile(1, 1, 5));
    TEST_ASSERT_EQUAL_INT(-1, profileIndexForTile(1, 3, 5));
    TEST_ASSERT_EQUAL_INT(3, profileIndexForTile(0, 3, 5));
    TEST_ASSERT_EQUAL_INT(-1, profileIndexForTile(0, 0, 0));
    TEST_ASSERT_EQUAL_INT(-1, profileIndexForTile(0, 4, 8));
    TEST_ASSERT_EQUAL_INT(-1, profileIndexForTile(0, -1, 8));
}

void test_paging_stops_at_both_ends() {
    TEST_ASSERT_FALSE(hasPrevPage(0));
    TEST_ASSERT_TRUE(hasPrevPage(1));
    TEST_ASSERT_FALSE(hasNextPage(0, 4));
    TEST_ASSERT_TRUE(hasNextPage(0, 5));
    TEST_ASSERT_TRUE(hasNextPage(1, 9));
    TEST_ASSERT_FALSE(hasNextPage(2, 9));
    TEST_ASSERT_FALSE(hasNextPage(0, 0));
}

void test_page_of_a_position() {
    TEST_ASSERT_EQUAL_INT(0, pageOf(0));
    TEST_ASSERT_EQUAL_INT(0, pageOf(3));
    TEST_ASSERT_EQUAL_INT(1, pageOf(4));
    TEST_ASSERT_EQUAL_INT(2, pageOf(8));
    TEST_ASSERT_EQUAL_INT(0, pageOf(-1));
}

void test_clamp_page_after_the_list_shrinks() {
    TEST_ASSERT_EQUAL_INT(1, clampPage(2, 5));
    TEST_ASSERT_EQUAL_INT(0, clampPage(3, 0));
    TEST_ASSERT_EQUAL_INT(0, clampPage(-1, 9));
    TEST_ASSERT_EQUAL_INT(2, clampPage(2, 9));
}

void test_grid_order_puts_a_non_favorite_current_profile_first() {
    const std::vector<int> order = gridOrder<std::string>({"current", "a", "b"}, {"a", "b"});
    TEST_ASSERT_EQUAL_INT(3, order.size());
    TEST_ASSERT_EQUAL_INT(0, order[0]);
    TEST_ASSERT_EQUAL_INT(1, order[1]);
    TEST_ASSERT_EQUAL_INT(2, order[2]);
}

void test_grid_order_keeps_a_favorite_current_profile_in_its_saved_place() {
    const std::vector<int> order = gridOrder<std::string>({"b", "a", "c"}, {"a", "b", "c"});
    TEST_ASSERT_EQUAL_INT(3, order.size());
    TEST_ASSERT_EQUAL_INT(1, order[0]);
    TEST_ASSERT_EQUAL_INT(0, order[1]);
    TEST_ASSERT_EQUAL_INT(2, order[2]);
}

void test_grid_order_skips_favorites_that_did_not_load() {
    const std::vector<int> order = gridOrder<std::string>({"a", "c"}, {"a", "missing", "c"});
    TEST_ASSERT_EQUAL_INT(2, order.size());
    TEST_ASSERT_EQUAL_INT(0, order[0]);
    TEST_ASSERT_EQUAL_INT(1, order[1]);
    TEST_ASSERT_EQUAL_INT(0, gridOrder<std::string>({}, {"a"}).size());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_page_count);
    RUN_TEST(test_tiles_on_a_partial_last_page_are_empty);
    RUN_TEST(test_paging_stops_at_both_ends);
    RUN_TEST(test_page_of_a_position);
    RUN_TEST(test_clamp_page_after_the_list_shrinks);
    RUN_TEST(test_grid_order_puts_a_non_favorite_current_profile_first);
    RUN_TEST(test_grid_order_keeps_a_favorite_current_profile_in_its_saved_place);
    RUN_TEST(test_grid_order_skips_favorites_that_did_not_load);
    return UNITY_END();
}
