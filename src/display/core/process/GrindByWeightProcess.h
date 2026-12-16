#ifndef GRINDBYWEIGHTPROCESS_H
#define GRINDBYWEIGHTPROCESS_H

#include <Arduino.h>
#include <display/core/GrindNotice.h>
#include <display/core/GrindRouting.h>
#include <display/core/constants.h>
#include <display/core/process/Process.h>
#include <functional>

// A grind that the grinder runs on its own scale (jaapp-gbw). GaggiMate energises nothing: no relay, no pump, and the
// predictive grind delay is never touched. The process only follows what the grinder reports (lead-in, grinding, weight,
// result) and ends with it; a user stop, a lost link or a start that never took effect end it too.
class GrindByWeightProcess : public Process {
  public:
    struct Link {
        std::function<GrindProgress()> progress; // what the grinder reports now
        std::function<bool()> available;         // false once the link or the capability is gone
        std::function<void()> stop;              // tells the grinder to stop (safe from any task)
    };

    GrindByWeightProcess(float target, uint32_t baselineResultSeq, Link link)
        : link(std::move(link)), tracker(target, baselineResultSeq, millis()) {}

    bool isRelayActive() override { return false; }
    bool isAltRelayActive() override { return false; }
    float getPumpValue() override { return 0.f; }

    void progress() override {
        if (tracker.isComplete(millis())) {
            computeNotice();
            return;
        }
        const bool sendStop = tracker.update(millis(), link.available(), link.progress());
        if (sendStop) {
            link.stop();
        }
        if (!tracker.isActive() && !logged) {
            logged = true;
            ESP_LOGI("GrindByWeight", "Grind ended (reason %d, %s), %.1f g of %.1f g", static_cast<int>(tracker.endReason()),
                     tracker.error().c_str(), tracker.weight(), tracker.targetWeight());
        }
        computeNotice();
    }

    // The short text for how this grind ended (see GrindNotice.h), once and only once; false when there is none, it is
    // not known yet or it was taken already. Caller holds the process lock. The notice is computed here as well because
    // the controller stops calling progress() as soon as the result window is over.
    bool takeNotice(std::string &out) {
        computeNotice();
        if (!noticeReady || noticeTaken) {
            return false;
        }
        noticeTaken = true;
        out = notice;
        return true;
    }

    bool isActive() override { return tracker.isActive(); }
    bool isComplete() override { return tracker.isComplete(millis()); }
    int getType() override { return MODE_GRIND; }
    // Weights come from the grinder, not from the scale stream.
    void updateVolume(double) override {}

    bool isDelegated() const override { return true; }
    void cancel() override {
        if (tracker.isActive()) {
            link.stop();
            tracker.stop(millis());
        }
    }

    const GbwGrindTracker &getTracker() const { return tracker; }

  private:
    // Decided once, when the tracker is complete (for a DONE grind that is after its result window).
    void computeNotice() {
        if (noticeDecided || !tracker.isComplete(millis())) {
            return;
        }
        noticeDecided = true;
        notice = grindEndNotice(tracker, link.progress());
        noticeReady = !notice.empty();
    }

    Link link;
    GbwGrindTracker tracker;
    bool logged = false;
    bool noticeDecided = false;
    bool noticeReady = false;
    bool noticeTaken = false;
    std::string notice;
};

#endif // GRINDBYWEIGHTPROCESS_H
