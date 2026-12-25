// Unit tests: local OTA admission and upload ownership state.
// Host-side, no ESP32/Arduino runtime — pio test -e native -f test_local_ota.

#include <unity.h>

#include <display/core/LocalOtaState.h>

static void test_reservation_blocks_process_start() {
    LocalOtaReservationGate gate;
    TEST_ASSERT_TRUE_MESSAGE(gate.tryReserve(false, false),
                             "reservation should succeed when no process/autotune is active");
    TEST_ASSERT_TRUE(gate.isReserved());
    TEST_ASSERT_FALSE_MESSAGE(gate.canStartProcess(false, false, false),
                              "process start must be blocked while local OTA is reserved");

    gate.release();
    TEST_ASSERT_TRUE_MESSAGE(gate.canStartProcess(false, false, false),
                             "process start should resume after reservation release");
}

static void test_active_process_or_autotune_blocks_reservation() {
    LocalOtaReservationGate gate;
    TEST_ASSERT_FALSE_MESSAGE(gate.tryReserve(true, false),
                              "active process must prevent local OTA reservation");
    TEST_ASSERT_FALSE_MESSAGE(gate.tryReserve(false, true),
                              "autotune must prevent local OTA reservation");
    TEST_ASSERT_FALSE(gate.isReserved());
}

static void test_second_upload_rejected_during_pending_flash_or_restart() {
    LocalOtaUploadState state;
    state.accept(1);
    state.markReserved();
    state.completeActive();

    TEST_ASSERT_FALSE_MESSAGE(state.canAccept(2, true, false, false),
                              "second upload must be rejected while controller flash is updating");
    TEST_ASSERT_FALSE_MESSAGE(state.canAccept(2, false, true, false),
                              "second upload must be rejected while display restart is pending");
    TEST_ASSERT_FALSE_MESSAGE(state.canAccept(2, false, false, true),
                              "second upload must be rejected while controller flash is pending");
    TEST_ASSERT_TRUE(state.isReserved());
}

static void test_completion_and_disconnect_of_rejected_upload_keep_reservation() {
    LocalOtaUploadState state;
    state.accept(1);
    state.markReserved();
    state.completeActive(); // upload A completed, awaiting confirmation

    TEST_ASSERT_FALSE_MESSAGE(state.canAccept(2, false, false, true),
                              "upload B must be rejected while upload A awaits confirmation");
    state.reject(2);
    TEST_ASSERT_TRUE(state.isRejected(2));
    TEST_ASSERT_TRUE(state.isReserved());

    // Rejected upload B completion path: clear its rejection record only.
    state.clearRejected(2);
    TEST_ASSERT_TRUE_MESSAGE(state.isReserved(),
                             "rejected upload completion must not release upload A's reservation");

    // Rejected upload B disconnect path: same cleanup, reservation remains held.
    state.reject(2);
    state.clearRejected(2);
    TEST_ASSERT_TRUE_MESSAGE(state.isReserved(),
                             "rejected upload disconnect must not release upload A's reservation");
    TEST_ASSERT_FALSE(state.hasActive());
}

static void test_active_disconnect_releases_reservation_and_promoted_file() {
    LocalOtaUploadState state;
    state.accept(1);
    state.markReserved();
    state.markPromoted();

    TEST_ASSERT_TRUE(state.isPromoted());
    state.cleanupActive();
    TEST_ASSERT_FALSE(state.hasActive());
    TEST_ASSERT_FALSE(state.isPromoted());
    state.releaseReservation();
    TEST_ASSERT_FALSE(state.isReserved());
}

void setUp(void) { /* No shared fixture state. */ }
void tearDown(void) { /* No shared fixture state. */ }

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_reservation_blocks_process_start);
    RUN_TEST(test_active_process_or_autotune_blocks_reservation);
    RUN_TEST(test_second_upload_rejected_during_pending_flash_or_restart);
    RUN_TEST(test_completion_and_disconnect_of_rejected_upload_keep_reservation);
    RUN_TEST(test_active_disconnect_releases_reservation_and_promoted_file);
    return UNITY_END();
}
