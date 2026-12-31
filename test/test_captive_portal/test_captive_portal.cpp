#include <unity.h>

#include "../../src/display/util/CaptivePortal.h"

void setUp() { /* no shared fixture state */ }
void tearDown() { /* no shared fixture state */ }

static void test_connectivity_check_hosts_are_foreign() {
    TEST_ASSERT_TRUE(isForeignHost("conn-service-eu-04.allawnos.com")); // OnePlus
    TEST_ASSERT_TRUE(isForeignHost("connectivitycheck.gstatic.com:80"));
    TEST_ASSERT_TRUE(isForeignHost("a.io"));
    TEST_ASSERT_TRUE(isForeignHost("1.example.com"));
    TEST_ASSERT_TRUE(isForeignHost("gaggimate.local.example.com"));
    TEST_ASSERT_TRUE(isForeignHost("connectivitycheck.gstatic.com.:80"));
}

static void test_the_displays_own_names_are_not_foreign() {
    TEST_ASSERT_FALSE(isForeignHost("192.0.2.1"));
    TEST_ASSERT_FALSE(isForeignHost("192.0.2.1:80"));
    TEST_ASSERT_FALSE(isForeignHost("[2001:db8::1]:80"));
    TEST_ASSERT_FALSE(isForeignHost("gaggimate.local"));
    TEST_ASSERT_FALSE(isForeignHost("GaggiMate.Local:80"));
    TEST_ASSERT_FALSE(isForeignHost("gaggimate.local."));
    TEST_ASSERT_FALSE(isForeignHost("gaggimate.local.:80"));
    TEST_ASSERT_FALSE(isForeignHost("gaggimate"));
    TEST_ASSERT_FALSE(isForeignHost(""));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_connectivity_check_hosts_are_foreign);
    RUN_TEST(test_the_displays_own_names_are_not_foreign);
    return UNITY_END();
}
