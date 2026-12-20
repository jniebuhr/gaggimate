#include <cstdint>
#include <unity.h>

static uint32_t clockMs;
static uint32_t millis() { return clockMs; }
#include <display/core/process/PressureFillProcess.h>

using Result = PressureFillProcess::Result;
struct Rig {
    FillSample sample{clockMs, 0, 95};
    bool allowed = true;
    Result result = Result::Running;
    int reports = 0;
    PressureFillProcess process;
    explicit Rig(float initial = 0)
        : sample{clockMs, initial, 95}, process(
                                            sample, [this]() { return sample; }, [this]() { return allowed; },
                                            [this](Result r) {
                                                result = r;
                                                reports++;
                                            }) {}
    void run(float pressure, int count) {
        for (int i = 0; i < count; ++i) {
            clockMs += 100;
            sample = {clockMs, pressure, 95};
            process.progress();
        }
    }
    void expect(Result r) {
        TEST_ASSERT_TRUE(result == r);
        TEST_ASSERT_TRUE(process.isComplete());
        TEST_ASSERT_EQUAL_FLOAT(0, process.getPumpValue());
        TEST_ASSERT_EQUAL(1, reports);
    }
};
void setUp() { clockMs = 0; }
void tearDown() {}
void target() {
    Rig r;
    TEST_ASSERT_FALSE(r.process.isRelayActive());
    TEST_ASSERT_EQUAL_FLOAT(100, r.process.getPumpValue());
    r.run(8.1f, 3);
    r.run(7.9f, 5);
    TEST_ASSERT_TRUE(r.process.isActive());
    r.run(8.2f, 5);
    r.expect(Result::Target);
}
void plateau() {
    Rig r;
    r.run(6.5f, 29);
    TEST_ASSERT_TRUE(r.process.isActive());
    r.run(6.48f, 1);
    r.expect(Result::Plateau);
}
void residual() {
    Rig r(5.954f);
    r.run(5.884f, 60);
    r.expect(Result::NoRise);
}
void falling() {
    Rig r;
    r.run(8.2f, 4);
    for (int i = 0; i < 30; i++)
        r.run(7.7f - i * .08f, 1);
    TEST_ASSERT_TRUE(r.process.isActive());
}
void stale() {
    Rig r;
    r.run(9, 1);
    clockMs += 800;
    r.process.progress();
    TEST_ASSERT_TRUE(r.process.isActive());
    clockMs += 200;
    r.process.progress();
    r.expect(Result::SensorError);
}
void invalid() {
    for (float p : {NAN, INFINITY, -1.f, 18.f}) {
        Rig r;
        r.run(p, 1);
        r.expect(Result::SensorError);
    }
}
void timeout() {
    Rig r;
    r.run(3, 201);
    r.expect(Result::Timeout);
}
void interlock() {
    Rig r;
    r.allowed = false;
    r.process.progress();
    r.expect(Result::Interlock);
}
void stopped() {
    Rig r;
    r.process.onStop();
    r.run(9, 20);
    TEST_ASSERT_TRUE(r.process.isComplete());
    TEST_ASSERT_EQUAL(0, r.reports);
}
void wraps() {
    clockMs = UINT32_MAX - 450;
    Rig r;
    r.run(9, 10);
    r.expect(Result::Target);
}
void hotSteamExit() {
    // E24 pressure samples relative to the first full-power frame. Pressure termination only.
    const FillSample baseline{0, 1.722f, 147.f};
    TEST_ASSERT_TRUE(baseline.valid(716));
    TEST_ASSERT_FALSE(baseline.skip(false));
    TEST_ASSERT_TRUE(baseline.skip(true));
    PressureFillDetector detector(baseline, 716);
    for (FillSample sample : {FillSample{716, 1.942f, 147.f},
                              {1125, 1.788f, 147.f},
                              {1739, 1.674f, 146.f},
                              {2252, 1.723f, 146.f},
                              {2665, 6.401f, 146.f},
                              {3071, 13.098f, 146.f},
                              {3583, 13.495f, 146.f}})
        TEST_ASSERT_TRUE(detector.update(sample.at, sample) == Result::Running);
    TEST_ASSERT_TRUE(detector.update(4095, {4095, 13.187f, 146.f}) == Result::Target);
}
void warmStart() {
    FillSample s{0, 0, 25};
    TEST_ASSERT_FALSE(s.skip(true));
    s.temperature = 95;
    TEST_ASSERT_TRUE(s.skip(true));
    TEST_ASSERT_FALSE(s.skip(false));
    s.pressure = 8;
    TEST_ASSERT_TRUE(s.skip(false));
}
void slowDrop() {
    Rig r;
    for (int i = 0; i < 40; ++i)
        r.run(7.f - i * .008f, 1);
    TEST_ASSERT_TRUE(r.process.isActive());
}
void missingFrames() {
    Rig r;
    r.run(9, 1);
    clockMs += 1100;
    r.run(9, 1);
    r.expect(Result::SensorError);
}
void compareHolds() {
    FillSample baseline{0, 0, 95};
    PressureFillDetector normal(baseline, 0), shorter(baseline, 0, 250, 1000);
    for (auto *detector : {&normal, &shorter})
        TEST_ASSERT_TRUE(detector->update(100, {100, 8, 95}) == Result::Running);
    TEST_ASSERT_TRUE(shorter.update(400, {400, 8, 95}) == Result::Target);
    TEST_ASSERT_TRUE(normal.update(400, {400, 8, 95}) == Result::Running);
    TEST_ASSERT_TRUE(normal.update(850, {850, 8, 95}) == Result::Target);
    TEST_ASSERT_TRUE(normal.update(30000, {}) == Result::Target);
}
void invalidBaseline() {
    PressureFillDetector detector({0, NAN, 95}, 0);
    TEST_ASSERT_TRUE(detector.update(100, {100, 9, 95}) == Result::SensorError);
}
int main() {
    UNITY_BEGIN();
    RUN_TEST(compareHolds);
    RUN_TEST(invalidBaseline);
    RUN_TEST(target);
    RUN_TEST(plateau);
    RUN_TEST(residual);
    RUN_TEST(falling);
    RUN_TEST(stale);
    RUN_TEST(invalid);
    RUN_TEST(timeout);
    RUN_TEST(interlock);
    RUN_TEST(stopped);
    RUN_TEST(wraps);
    RUN_TEST(hotSteamExit);
    RUN_TEST(warmStart);
    RUN_TEST(slowDrop);
    RUN_TEST(missingFrames);
    return UNITY_END();
}
