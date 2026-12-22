#pragma once

#include <cmath>
#include <cstdint>

struct FillSample {
    uint32_t at = 0;
    float pressure = 0;
    float temperature = 0; // probe temperature, before the user offset
    static constexpr float targetBar = 8.0f;
    static constexpr uint32_t maxAgeMs = 1000;
    bool skip(bool startup) const {
        // Avoid cold-water injection after a warm display restart, or pumping against residual pressure.
        return (startup && temperature >= 80.f) || pressure >= targetBar;
    }
    bool valid(uint32_t now) const {
        return now - at < maxAgeMs && std::isfinite(pressure) && pressure >= 0 && pressure <= 16 && std::isfinite(temperature) &&
               temperature > 0;
    }
};

// Timestamps are monotonic milliseconds. Only fresh frames advance the hold timers.
class PressureFillDetector {
  public:
    enum class Result { Running, Target, Plateau, SensorError, NoRise, Timeout, Interlock, Cancelled };
    static constexpr uint32_t maxRunMs = 20000;
    explicit PressureFillDetector(FillSample initial, uint32_t started, uint32_t targetHoldMs = 750,
                                  uint32_t plateauHoldMs = 1500)
        : initial(initial), started(started), last(initial.at), targetHoldMs(targetHoldMs), plateauHoldMs(plateauHoldMs) {
        if (!initial.valid(started))
            result = Result::SensorError;
    }
    Result update(uint32_t now, const FillSample &sample) {
        if (result != Result::Running)
            return result;
        const uint32_t elapsed = now - started;
        if (elapsed >= maxRunMs)
            return result = Result::Timeout;
        if (!sample.valid(now) || sample.at - last >= FillSample::maxAgeMs)
            return result = Result::SensorError;
        if (sample.at == last)
            return result;
        last = sample.at;
        const float pressure = sample.pressure;
        // Static residual pressure is not evidence that the pump delivered water.
        if (pressure < initial.pressure + 0.2f && pressure < FillSample::targetBar) {
            above = tracking = false;
            if (elapsed >= 6000)
                return result = Result::NoRise;
            return result;
        }
        if (pressure >= FillSample::targetBar && !above) {
            above = true;
            aboveSince = last;
        } else if (pressure < FillSample::targetBar - 0.2f) {
            above = false;
        }
        if (above && last - aboveSince >= targetHoldMs)
            return result = Result::Target;

        // Unlike the wizard's peak test, require a sustained band, not just absence of a new high.
        if (pressure < 5.f) {
            tracking = false;
        } else if (!tracking || pressure < reference - 0.05f || pressure > reference + 0.15f) {
            reference = pressure;
            stableSince = last;
            tracking = true;
        } else if (elapsed >= 3000 && last - stableSince >= plateauHoldMs) {
            return result = Result::Plateau;
        }
        return result;
    }

  private:
    FillSample initial;
    uint32_t started, last;
    uint32_t targetHoldMs, plateauHoldMs;
    uint32_t aboveSince = 0, stableSince = 0;
    float reference = 0;
    bool above = false, tracking = false;
    Result result = Result::Running;
};
