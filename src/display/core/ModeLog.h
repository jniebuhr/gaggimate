#pragma once

#include <cstdint>
#include <ctime>
#include <mutex>
#include <vector>

enum class ModeSource : uint8_t { SYSTEM, TOUCH, BUTTON, WEB, SCHEDULE, IDLE, HOMEKIT, CLEANING, GRINDER };

inline const char *modeSourceKey(ModeSource source) {
    static constexpr const char *KEYS[] = {"system", "touch",   "button",   "web",    "schedule",
                                           "idle",   "homekit", "cleaning", "grinder"};
    return KEYS[static_cast<uint8_t>(source)];
}

struct ModeOrigin {
    ModeSource source;
    uint32_t ip; // only set for WEB

    ModeOrigin(ModeSource source = ModeSource::SYSTEM, uint32_t ip = 0) : source(source), ip(ip) {}
};

struct ModeChange {
    time_t time;
    int from;
    int to;
    ModeOrigin origin;
};

// The last mode changes and who asked for them, newest first. Modes change from several tasks, hence the lock.
class ModeLog {
  public:
    static constexpr size_t MAX_ENTRIES = 32;

    void add(const ModeChange &change) {
        std::lock_guard<std::mutex> guard(mutex);
        changes.insert(changes.begin(), change);
        if (changes.size() > MAX_ENTRIES)
            changes.pop_back();
    }

    std::vector<ModeChange> get() const {
        std::lock_guard<std::mutex> guard(mutex);
        return changes;
    }

  private:
    mutable std::mutex mutex;
    std::vector<ModeChange> changes;
};
