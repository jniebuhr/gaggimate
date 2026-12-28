// Production-path regression tests: Controller::startProcess(),
// Controller::tryReserveLocalOta(), and their shared processMutex in both
// orderings. Host-side via sim platform shims; run with:
//   pio test -e native-controller -f test_local_ota_production

#include <unity.h>

#include <atomic>
#include <chrono>
#include <thread>

#include <display/core/Controller.h>
#include <display/core/process/Process.h>

class TestProcess : public Process {
  public:
    bool isRelayActive() override { return false; }
    bool isAltRelayActive() override { return false; }
    float getPumpValue() override { return 0.0f; }
    void progress() override {}
    bool isActive() override { return true; }
    bool isComplete() override { return false; }
    int getType() override { return MODE_BREW; }
    void updateVolume(double) override {}
};

static void test_reservation_first_blocks_controller_start_process() {
    Controller controller;
    controller.setMode(MODE_STANDBY);
    TEST_ASSERT_TRUE_MESSAGE(controller.isMachineHardwareReady(), "controller should be hardware-ready in this fixture");
    TEST_ASSERT_TRUE_MESSAGE(controller.tryReserveLocalOta(), "reservation should succeed while no process is active");
    TEST_ASSERT_TRUE(controller.isLocalOtaReserved());

    controller.startProcess(new TestProcess());
    TEST_ASSERT_FALSE_MESSAGE(controller.isActive(), "Controller::startProcess must be blocked while local OTA is reserved");
    TEST_ASSERT_TRUE(controller.isLocalOtaReserved());

    controller.setLocalOtaReserved(false);
    controller.startProcess(new TestProcess());
    TEST_ASSERT_TRUE_MESSAGE(controller.isActive(), "Controller::startProcess should resume after reservation release");
    controller.deactivate();
}

static void test_process_start_first_blocks_controller_reservation() {
    Controller controller;
    controller.setMode(MODE_STANDBY);

    controller.startProcess(new TestProcess());
    TEST_ASSERT_TRUE_MESSAGE(controller.isActive(), "Controller::startProcess should start a process before reservation");
    TEST_ASSERT_FALSE_MESSAGE(controller.tryReserveLocalOta(), "Controller::tryReserveLocalOta must be blocked while a process is active");
    TEST_ASSERT_FALSE(controller.isLocalOtaReserved());

    controller.deactivate();
}

static void test_shared_process_lock_serializes_reservation_and_start() {
    Controller controller;
    controller.setMode(MODE_STANDBY);

    std::atomic<bool> holderReady{false};
    std::atomic<bool> releaseHolder{false};
    std::atomic<bool> reservationCompleted{false};
    std::atomic<bool> reservationResult{false};

    std::thread holder([&] {
        std::lock_guard<std::recursive_mutex> guard(controller.getProcessLock());
        holderReady.store(true);
        while (!releaseHolder.load())
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
    });
    while (!holderReady.load())
        std::this_thread::sleep_for(std::chrono::milliseconds(5));

    std::thread installer([&] {
        reservationResult.store(controller.tryReserveLocalOta());
        reservationCompleted.store(true);
    });

    // The installer must block on Controller's shared processMutex while the holder owns it.
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    TEST_ASSERT_FALSE_MESSAGE(reservationCompleted.load(), "reservation must wait for Controller::getProcessLock()");

    releaseHolder.store(true);
    holder.join();
    installer.join();

    TEST_ASSERT_TRUE(reservationCompleted.load());
    TEST_ASSERT_TRUE(reservationResult.load());
    TEST_ASSERT_TRUE(controller.isLocalOtaReserved());
}

void setUp(void) { /* No shared fixture state. */ }
void tearDown(void) { /* No shared fixture state. */ }

int main(int argc, char **argv) {
    UNITY_BEGIN();
    RUN_TEST(test_reservation_first_blocks_controller_start_process);
    RUN_TEST(test_process_start_first_blocks_controller_reservation);
    RUN_TEST(test_shared_process_lock_serializes_reservation_and_start);
    return UNITY_END();
}
