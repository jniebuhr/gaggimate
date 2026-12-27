#pragma once

#include <climits>
#include <initializer_list>
#include <string_view>

namespace ota {
// Match the three integer components consumed by from_string(), without atoi's partial conversions.
inline bool consumeVersionNumber(std::string_view &text, bool allowLeadingZeros = false) {
    if (text.empty() || text.front() < '0' || text.front() > '9')
        return false;
    int value = 0;
    const bool leadingZero = text.front() == '0';
    const auto start = text.size();
    while (!text.empty() && text.front() >= '0' && text.front() <= '9') {
        const int digit = text.front() - '0';
        if (value > (INT_MAX - digit) / 10)
            return false;
        value = value * 10 + digit;
        text.remove_prefix(1);
    }
    return allowLeadingZeros || !leadingZero || start - text.size() == 1;
}

inline bool validVersionSuffix(std::string_view text) {
    // semver_compare accumulates digit runs in a signed long (32 bits on ESP32).
    while (!text.empty()) {
        const char c = text.front();
        if (c == '-' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))
            text.remove_prefix(1);
        else if (!consumeVersionNumber(text, true))
            return false;
    }
    return true;
}

// Release tags and nightly git-describe versions, e.g. v1.10.0-25-ga224bdb7.
inline bool validReleaseVersion(std::string_view text) {
    for (char separator : {'v', '.', '.'}) {
        if (text.empty() || text.front() != separator)
            return false;
        text.remove_prefix(1);
        if (!consumeVersionNumber(text))
            return false;
    }
    if (text.empty())
        return true;
    if (text.front() != '-' || text.size() == 1)
        return false;
    return validVersionSuffix(text.substr(1));
}
} // namespace ota
