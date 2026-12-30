#pragma once

#include <mutex>

// WebSocket callbacks only post requests. The loop owns GitHubOTA and persistent settings.
class OtaRequests {
  public:
    enum class Target { None, Display, Controller, Both };
    enum class Channel { Unchanged, Latest, Nightly };
    struct Pending {
        Target target = Target::None;
        Channel channel = Channel::Unchanged;
        bool status = false;
    };

    bool settings(Channel channel) {
        std::lock_guard<std::mutex> lock(mutex);
        if (channel != Channel::Unchanged && updating)
            return false; // A successful flash reboots before a deferred change could be applied.
        pending.status = true;
        if (channel != Channel::Unchanged)
            pending.channel = channel;
        return true;
    }

    bool start(Target target, bool idle) {
        std::lock_guard<std::mutex> lock(mutex);
        // Never start from a cached release while changing channels.
        if (target == Target::None || updating || changingChannel || pending.channel != Channel::Unchanged)
            return false;
        // The process may finish before the loop calls take(). Only queue a status reply.
        if (!idle) {
            pending.status = true;
            return false;
        }
        pending.target = target;
        updating = true;
        return true;
    }

    Pending take(bool idle) {
        std::lock_guard<std::mutex> lock(mutex);
        Pending result = pending;
        pending.status = false;
        pending.target = Target::None;
        if (!idle) {
            // Never queue a flash for later without another explicit start.
            if (result.target != Target::None) {
                result.target = Target::None;
                result.status = true;
                updating = false;
            }
            result.channel = Channel::Unchanged;
        } else if (pending.channel != Channel::Unchanged) {
            changingChannel = true;
            pending.channel = Channel::Unchanged;
        }
        return result;
    }

    bool channelPending() {
        std::lock_guard<std::mutex> lock(mutex);
        return changingChannel || pending.channel != Channel::Unchanged;
    }

    void finish() {
        std::lock_guard<std::mutex> lock(mutex);
        updating = false;
        changingChannel = false;
    }

  private:
    std::mutex mutex;
    Pending pending;
    bool updating = false;
    bool changingChannel = false;
};
