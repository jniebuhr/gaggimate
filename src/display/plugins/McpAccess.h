#pragma once
#include <string_view>

namespace mcp {
inline bool matchesKey(std::string_view expected, std::string_view supplied) {
    if (expected.size() != 64 || supplied.size() != 64)
        return false;
    unsigned diff = 0;
    for (size_t i = 0; i < 64; ++i)
        diff |= expected[i] ^ supplied[i];
    return diff == 0;
}

// Older records contain just the token, or token + 64-byte owner key + write flag.
// New records keep the token and write flag together in one NVS value.
inline bool readAccess(std::string_view record, bool &writes) {
    writes = false;
    if (record.size() == 64)
        return true;
    if (record.size() != 65 && record.size() != 129)
        return false;
    // A pre-deletion write grant ('1') must not silently acquire destructive tools.
    writes = record.size() == 65 && record.back() == '2';
    return writes || record.back() == '0' || record.back() == '1';
}

// Capacitor omits Origin; a supplied browser origin must match the validated machine host.
inline bool allowedOrigin(bool present, std::string_view origin, std::string_view host) {
    if (!present)
        return true;
    const auto separator = origin.find("://");
    return separator != std::string_view::npos && origin.substr(0, separator) == "http" && !host.empty() &&
           origin.substr(separator + 3) == host;
}

inline int checkAction(std::string_view action, bool enabled) {
    if (!enabled)
        return action == "enable" ? 200 : 409;
    if (action == "reveal")
        return 200;
    return action == "disable" || action == "rotate" || action == "unlock" || action == "lock" ? 200 : 400;
}
} // namespace mcp
