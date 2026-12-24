#pragma once

#include <cstdint>
#include <cstring>

class DeviceIdentity {
  public:
    enum class ReadResult { Found, Missing, Error };
    bool begin(bool radioReady);
    const char *get() const { return id[0] ? id : nullptr; }

    template <typename Read, typename Save, typename Random>
    bool load(Read read, Save save, Random randomWord, bool allowCreation = true) {
        if (get())
            return true;
        char candidate[37] = {};
        const auto result = read(candidate, sizeof(candidate));
        if (result == ReadResult::Error)
            return false;
        if (result == ReadResult::Missing) {
            if (!allowCreation)
                return false;
            // UUIDv4: set the version and RFC 9562 variant after filling the random bits.
            constexpr char hex[] = "0123456789abcdef";
            uint8_t bytes[16];
            for (size_t i = 0; i < sizeof(bytes); i += 4) {
                const uint32_t word = randomWord();
                std::memcpy(bytes + i, &word, sizeof(word));
            }
            bytes[6] = (bytes[6] & 0x0f) | 0x40;
            bytes[8] = (bytes[8] & 0x3f) | 0x80;
            int pos = 0;
            for (const auto byte : bytes) {
                if (separator(pos))
                    candidate[pos++] = '-';
                candidate[pos++] = hex[byte >> 4];
                candidate[pos++] = hex[byte & 0x0f];
            }
            candidate[pos] = '\0';

            // Keep the new UUID private until it can be recovered on the next boot.
            if (!save(candidate))
                return false;
        } else if (!valid(candidate)) {
            return false;
        }
        std::memcpy(id, candidate, sizeof(id));
        return true;
    }

  private:
    char id[37] = {};
    static bool separator(int i) { return i == 8 || i == 13 || i == 18 || i == 23; }
    static bool valid(const char *value) {
        for (int i = 0; i < 36; ++i) {
            const char c = value[i];
            if (separator(i) ? c != '-' : !((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
                return false;
        }
        return value[36] == '\0' && value[14] == '4' && std::strchr("89ab", value[19]);
    }
};
