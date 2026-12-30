#pragma once

#include <cstddef>
#include <cstdint>

// A message can span multiple WebSocket frames, each delivered in several TCP chunks.
template <class Buffer> class WebSocketMessage {
  public:
    static constexpr size_t maxBytes = 64 * 1024;
    enum class Result { Pending, Complete, Invalid, TooLarge };

    Result ignoreBinary() {
        // Binary messages are unsupported, but may not interrupt a fragmented text message.
        if (remaining || expectingContinuation)
            return reject(Result::Invalid);
        return Result::Pending;
    }

    Result append(bool continuation, bool isFinal, uint64_t index, uint64_t frameLength, const uint8_t *data, size_t len,
                  Buffer &complete) {
        if (index == 0) {
            if (remaining || continuation != expectingContinuation)
                return reject(Result::Invalid);
            if (frameLength > maxBytes - pending.size())
                return reject(Result::TooLarge);
            remaining = frameLength;
            if (!continuation)
                pending.reserve(static_cast<size_t>(frameLength));
        }
        if (index > frameLength || frameLength - index != remaining || len > remaining)
            return reject(Result::Invalid);
        if (len)
            pending.append(reinterpret_cast<const char *>(data), len);
        remaining -= len;
        if (remaining)
            return Result::Pending;
        expectingContinuation = !isFinal;
        if (!isFinal)
            return Result::Pending;
        complete.swap(pending);
        return Result::Complete;
    }

  private:
    Result reject(Result result) {
        Buffer{}.swap(pending);
        remaining = 0;
        expectingContinuation = false;
        return result;
    }

    Buffer pending;
    uint64_t remaining = 0;
    bool expectingContinuation = false;
};
