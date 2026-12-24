#pragma once
#include <ArduinoJson.h>
#include <algorithm>
#include <string_view>

namespace mcp {
inline bool consumeUtf8Tail(std::string_view s, size_t &i, unsigned char lead) {
    if (lead < 0xc2 || lead > 0xf4)
        return false;
    size_t count = 1;
    if (lead >= 0xf0)
        count = 3;
    else if (lead >= 0xe0)
        count = 2;
    if (s.size() - i < count)
        return false;
    // Exclude overlong encodings, surrogates and code points above U+10FFFF.
    const unsigned char next = s[i];
    if ((lead == 0xe0 && next < 0xa0) || (lead == 0xed && next >= 0xa0) || (lead == 0xf0 && next < 0x90) ||
        (lead == 0xf4 && next >= 0x90))
        return false;
    const auto tail = s.substr(i, count);
    i += count;
    return std::all_of(tail.begin(), tail.end(), [](unsigned char c) { return (c & 0xc0) == 0x80; });
}

inline bool validText(JsonVariantConst v, size_t limit, bool multiline = false) {
    auto str = v.as<JsonString>();
    if (!str || str.size() > limit)
        return false;
    const std::string_view s(str.c_str(), str.size());
    // ArduinoJson accepts raw bytes; reject malformed UTF-8 before passing strings to the display.
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i++];
        if (c == 127 || (c < 32 && !(multiline && (c == '\n' || c == '\r' || c == '\t'))))
            return false;
        if (c < 128)
            continue;
        if (!consumeUtf8Tail(s, i, c))
            return false;
    }
    return true;
}
} // namespace mcp
