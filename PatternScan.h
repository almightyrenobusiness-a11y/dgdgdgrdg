#pragma once
#include <cstdint>
#include <cstddef>

namespace PatternScan {
    size_t Find(const uint8_t* buf, size_t bufSize, const char* pattern);
}
