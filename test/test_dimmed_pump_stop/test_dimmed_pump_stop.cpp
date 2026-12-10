// Unit tests: DimmedPump stop synchronization and post-stop flow/volume behavior.
// Host-side, no ESP32/Arduino runtime — pio test -e native -f test_dimmed_pump_stop.

#include <unity.h>

#include <atomic>
#include <cstdint>
#include <thread>

#include "ControllerConfig.h"

// Stub Arduino / ESP-IDF / FreeRTOS symbols needed by DimmedPump & PressureController.
#define ESP_LOGI(...) ((void)0)
#define ESP_LOGV(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define ESP_LOGE(...) ((void)0)

constexpr int FALLING = 2;
constexpr uint32_t configMINIMAL_STACK_SIZE = 1024;
struct FakeTaskHandle;
using xTaskHandle = FakeTaskHandle *;
using TickType_t = uint32_t;

static inline TickType_t xTaskGetTickCount() { return 0; }
static inline TickType_t pdMS_TO_TICKS(uint32_t ms) { return ms; }
static inline void xTaskDelayUntil(TickType_t *, TickType_t) { /* host test stub */ }

template <typename Fn, typename Arg>
static inline void xTaskCreate(Fn, const char *, uint32_t, Arg, uint32_t, xTaskHandle *) {
    /* host test stub */
}

static std::atomic<int64_t> &fakeTimeUs() {
    static std::atomic<int64_t> value{0};
    return value;
}

static std::atomic<int> &fakePsmDuty() {
    static std::atomic<int> value{0};
    return value;
}

static int64_t esp_timer_get_time() { return fakeTimeUs().load(); }

// Stub PSM header.
#define PSM_h
class PSM {
  public:
    PSM(uint8_t, uint8_t, int, int, int, int) { /* host test stub */ }
    void set(int value) const { fakePsmDuty().store(value); }
    unsigned int cps() const { return 60; }
    void setDivider(int) const { /* host test stub */ }
};

// Stub PressureSensor header.
#define PRESSURESENSOR_H
class PressureSensor {
  public:
    bool consumeAverage() const { return true; }
    float getAveragedPressure() const { return pressure.load(); }
    float getSampleTime() const { return 0.03f; }
    std::atomic<float> pressure{0.0f};
};

// Stub headers pulled in by DimmedPump.cpp that it doesn't actually use.
#define EXTENSIONIOXL9555_HPP
#define GAGGIMATECONTROLLER_H

#include "PressureController/PressureController.cpp"
#include "SimpleKalmanFilter/SimpleKalmanFilter.cpp"
#include "peripherals/DimmedPump.cpp"

void Pump::setup() { /* abstract-like base stub for native link */ }
void Pump::loop() { /* abstract-like base stub for native link */ }
void Pump::setPower(float) { /* abstract-like base stub for native link */ }
float *Pump::getPumpPowerPtr() { return nullptr; }

static void advanceMs(int64_t ms) { fakeTimeUs().fetch_add(ms * 1000); }

void setUp() {
    fakeTimeUs().store(1000000);
    fakePsmDuty().store(0);
}
void tearDown() { /* setUp resets fake clock and PSM duty */ }

void test_stop_clears_flow_and_halts_pumped_water_as_pressure_decays() {
    PressureSensor sensor;
    sensor.pressure.store(4.5f);
    DimmedPump pump(1, 2, &sensor, PressureControlRate::Hz60);
    pump.setPumpFlowCoeff(9.0f, 3.5f);
    pump.setValveState(true);
    pump.setFlowTarget(3.5f, 9.5f);

    // Run 30 ticks (~1s) at 4.5 bar to spin up flow and LPF estimators.
    for (int i = 0; i < 30; ++i) {
        advanceMs(33);
        pump.loop();
    }
    TEST_ASSERT_GREATER_THAN_FLOAT(2.0f, pump.getPumpFlow());
    TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, pump.getPowerTarget());

    // Stop shot and close valve; pressure decays 4.5 -> 1.1 bar over 3s.
    pump.setPower(0.0f);
    pump.setValveState(false);
    const float pumpedAtStop = pump.getPumpedWater();

    for (int i = 0; i < 90; ++i) {
        sensor.pressure.store(4.5f - (3.4f * (static_cast<float>(i + 1) / 90.0f)));
        advanceMs(33);
        pump.loop();
        TEST_ASSERT_EQUAL_INT(0, fakePsmDuty().load());
        TEST_ASSERT_EQUAL_FLOAT(0.0f, pump.getPowerTarget());
        TEST_ASSERT_EQUAL_FLOAT(0.0f, pump.getPumpFlow());
        TEST_ASSERT_EQUAL_FLOAT(pumpedAtStop, pump.getPumpedWater());
    }
}

void test_stop_with_binary_mode_and_min_power() {
    PressureSensor sensor;
    sensor.pressure.store(4.5f);
    DimmedPump pump(1, 2, &sensor, PressureControlRate::Hz60);
    pump.setPumpFlowCoeff(9.0f, 3.5f);
    pump.setBinaryMode(true);
    pump.setMinPower(25.0f);
    pump.setValveState(true);
    pump.setFlowTarget(3.5f, 9.5f);

    for (int i = 0; i < 20; ++i) {
        advanceMs(33);
        pump.loop();
    }

    pump.setPower(0.0f);
    pump.setValveState(false);
    const float pumpedAtStop = pump.getPumpedWater();

    for (int i = 0; i < 30; ++i) {
        sensor.pressure.store(2.0f);
        advanceMs(33);
        pump.loop();
        TEST_ASSERT_EQUAL_INT(0, fakePsmDuty().load());
        TEST_ASSERT_EQUAL_FLOAT(0.0f, pump.getPowerTarget());
        TEST_ASSERT_EQUAL_FLOAT(0.0f, pump.getPumpFlow());
        TEST_ASSERT_EQUAL_FLOAT(pumpedAtStop, pump.getPumpedWater());
    }
}

void test_concurrent_loop_and_stop_never_leaves_phantom_flow() {
    PressureSensor sensor;
    sensor.pressure.store(4.5f);
    DimmedPump pump(1, 2, &sensor, PressureControlRate::Hz60);
    pump.setPumpFlowCoeff(9.0f, 3.5f);
    pump.setValveState(true);

    std::atomic<bool> stopLoop{false};
    std::atomic<uint32_t> loopTicks{0};
    std::thread loopThread([&stopLoop, &loopTicks, &pump]() {
        while (!stopLoop.load()) {
            advanceMs(33);
            pump.loop();
            loopTicks.fetch_add(1);
        }
    });

    // Repeatedly start FLOW control, race setPower(0) against loop(), and verify each stop while loopThread stays active.
    // Record any mismatch and join the worker before asserting so Unity's longjmp cannot unwind past a live std::thread.
    int observedDuty = 0;
    float observedPower = 0.0f;
    float observedFlow = 0.0f;
    float observedPumped = 0.0f;
    float expectedPumped = 0.0f;
    for (int iter = 0; iter < 200; ++iter) {
        sensor.pressure.store(4.5f);
        const uint32_t beforeStart = loopTicks.load();
        pump.setFlowTarget(3.5f, 9.5f);
        while (loopTicks.load() == beforeStart) {
            std::this_thread::yield();
        }

        pump.setPower(0.0f);
        expectedPumped = pump.getPumpedWater();
        const uint32_t ticksAtStop = loopTicks.load();
        sensor.pressure.store(1.5f);
        while (loopTicks.load() < ticksAtStop + 2U) {
            std::this_thread::yield();
        }

        observedDuty = fakePsmDuty().load();
        observedPower = pump.getPowerTarget();
        observedFlow = pump.getPumpFlow();
        observedPumped = pump.getPumpedWater();
        if (observedDuty != 0 || observedPower != 0.0f || observedFlow != 0.0f || observedPumped != expectedPumped) {
            break;
        }
    }

    stopLoop.store(true);
    loopThread.join();

    TEST_ASSERT_EQUAL_INT(0, observedDuty);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, observedPower);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, observedFlow);
    TEST_ASSERT_EQUAL_FLOAT(expectedPumped, observedPumped);

    // After the final setPower(0), decaying pressure must not revive flow or pumped water.
    const float pumpedAtStop = pump.getPumpedWater();
    for (int i = 0; i < 60; ++i) {
        sensor.pressure.store(4.5f - (3.4f * (static_cast<float>(i + 1) / 60.0f)));
        advanceMs(33);
        pump.loop();
        TEST_ASSERT_EQUAL_INT(0, fakePsmDuty().load());
        TEST_ASSERT_EQUAL_FLOAT(0.0f, pump.getPowerTarget());
        TEST_ASSERT_EQUAL_FLOAT(0.0f, pump.getPumpFlow());
        TEST_ASSERT_EQUAL_FLOAT(pumpedAtStop, pump.getPumpedWater());
    }
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_stop_clears_flow_and_halts_pumped_water_as_pressure_decays);
    RUN_TEST(test_stop_with_binary_mode_and_min_power);
    RUN_TEST(test_concurrent_loop_and_stop_never_leaves_phantom_flow);
    return UNITY_END();
}
