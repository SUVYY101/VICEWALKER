#pragma once
#include <cstdint>
#include <string>
#include <string_view>

// Capture selector suffixes use @ followed by the exact eight-digit kit ID.
inline bool ParseCaptureKit(std::string& name, uint32_t& kit) {
    const auto at = name.find('@');
    if (at == std::string::npos || name.size() - at != 9) return false;
    uint32_t value = 0;
    for (char c : std::string_view(name).substr(at + 1)) {
        unsigned digit;
        if (c >= '0' && c <= '9') digit = c - '0';
        else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
        else return false;
        value = (value << 4) | digit;
    }
    name.resize(at);
    kit = value;
    return true;
}
