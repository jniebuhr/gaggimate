// Offline only. See scripts/README.md for the recorder and CSV format.
#include <algorithm>
#include <display/core/process/PressureFillDetector.h>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

using Result = PressureFillDetector::Result;

struct Run {
    uint32_t start;
    PressureFillDetector current, shorter;
    uint32_t aboveSince = 0;
    bool above = false, originalDone = false;
    float peakSlope = 0;

    Run(FillSample baseline, uint32_t now) : start(now), current(baseline, now), shorter(baseline, now, 250, 1000) {
        std::cout << "pump start " << now << " ms, baseline " << baseline.pressure << " bar\n";
    }
    void update(FillSample previous, FillSample sample) {
        const auto dt = sample.at - previous.at;
        if (dt > 0)
            peakSlope = std::max(peakSlope, (sample.pressure - previous.pressure) * 1000.f / dt);
        if (sample.pressure < 8.f)
            above = false;
        else if (!above) {
            aboveSince = sample.at;
            above = true;
        }
        if (above && !originalDone && sample.at - aboveSince >= 1500) {
            std::cout << "  original target: " << sample.at - start << " ms\n";
            originalDone = true;
        }
        compare(current, currentDone, "current", sample);
        compare(shorter, shorterDone, "shorter", sample);
    }
    void compare(PressureFillDetector &detector, bool &done, const char *label, FillSample sample) {
        const auto result = detector.update(sample.at, sample);
        if (result == Result::Running)
            return;
        if (done)
            return;
        done = true;
        const char *reason = result == Result::Target ? "target" : result == Result::Plateau ? "plateau" : "abort";
        std::cout << "  " << label << " " << reason << ": " << sample.at - start << " ms\n";
    }
    bool currentDone = false, shorterDone = false;
};

int main() {
    std::string line;
    if (!std::getline(std::cin, line) || line.find("ms,pr,pw,ct,") != 0) {
        std::cerr << "Expected record_refill.py CSV on stdin\n";
        return 1;
    }
    std::optional<Run> run;
    FillSample previous;
    bool haveBaseline = false;
    while (std::getline(std::cin, line)) {
        std::istringstream row(line);
        FillSample sample;
        float power;
        char a, b, c;
        if (!(row >> sample.at >> a >> sample.pressure >> b >> power >> c >> sample.temperature) || a != ',' || b != ',' ||
            c != ',' || !sample.valid(sample.at) || !std::isfinite(power) ||
            (power > 0 && sample.at - previous.at >= FillSample::maxAgeMs)) {
            if (run)
                std::cout << "  incomplete: invalid or missing telemetry\n";
            run.reset();
            haveBaseline = false;
            previous = sample;
            continue;
        }
        if (power <= 0) {
            if (run && sample.at - previous.at >= FillSample::maxAgeMs)
                std::cout << "  incomplete: missing telemetry before stop\n";
            else if (run)
                std::cout << "  observed duration: " << sample.at - run->start << " ms, peak slope: " << run->peakSlope
                          << " bar/s\n";
            run.reset();
            haveBaseline = true;
        } else if (haveBaseline) {
            if (!run)
                run.emplace(previous, sample.at);
            run->update(previous, sample);
        }
        previous = sample;
    }
    if (run)
        std::cout << "  incomplete: recording ended while pumping\n";
}
