#ifndef PRESSUREFILLPROCESS_H
#define PRESSUREFILLPROCESS_H

#include <Arduino.h>
#include <display/core/constants.h>
#include <display/core/process/PressureFillDetector.h>
#include <display/core/process/Process.h>
#include <functional>
#include <utility>

class PressureFillProcess : public Process {
  public:
    using Result = PressureFillDetector::Result;
    using Reader = std::function<FillSample()>;
    using Interlock = std::function<bool()>;
    using Reporter = std::function<void(Result)>;

    PressureFillProcess(FillSample initial, Reader read, Interlock allowed, Reporter report)
        : read(std::move(read)), allowed(std::move(allowed)), report(std::move(report)), detector(initial, millis()) {}

    bool isRelayActive() override { return false; }
    bool isAltRelayActive() override { return false; }
    float getPumpValue() override { return isActive() ? 100.f : 0.f; }
    int getType() override { return MODE_WATER; }
    void updateVolume(double) override {}
    bool isActive() override { return result == Result::Running; }
    bool isComplete() override { return !isActive(); }
    void onStop() override {
        if (isActive())
            result = Result::Cancelled; // lastProcess must not keep evaluating after a manual stop
    }

    void progress() override {
        if (!isActive())
            return;
        const auto sample = read();
        result = allowed() ? detector.update(millis(), sample) : Result::Interlock;
        if (!isActive())
            report(result);
    }

  private:
    Reader read;
    Interlock allowed;
    Reporter report;
    PressureFillDetector detector;
    Result result = Result::Running;
};

#endif
