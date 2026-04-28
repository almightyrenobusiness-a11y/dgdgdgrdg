#include "PatternScan.h"
#include <vector>
#include <string>
#include <cctype>
#include <cstdlib>

namespace {
    bool ParsePattern(const char* pattern, std::vector<uint8_t>& bytes, std::string& mask) {
        bytes.clear(); mask.clear();
        const char* p = pattern;
        while (*p) {
            while (*p == ' ') ++p;
            if (!*p) break;
            if (*p == '?') { bytes.push_back(0); mask.push_back('?'); ++p; if (*p == '?') ++p; }
            else {
                if (!isxdigit((unsigned char)p[0]) || !isxdigit((unsigned char)p[1])) return false;
                char hex[3] = { p[0], p[1], 0 };
                bytes.push_back((uint8_t)strtoul(hex, nullptr, 16));
                mask.push_back('x'); p += 2;
            }
        }
        return !bytes.empty();
    }
}

namespace PatternScan {
    size_t Find(const uint8_t* buf, size_t bufSize, const char* pattern) {
        std::vector<uint8_t> bytes; std::string mask;
        if (!ParsePattern(pattern, bytes, mask)) return SIZE_MAX;
        if (bufSize < bytes.size()) return SIZE_MAX;
        size_t end = bufSize - bytes.size();
        for (size_t i = 0; i <= end; ++i) {
            bool hit = true;
            for (size_t j = 0; j < bytes.size(); ++j) {
                if (mask[j] == 'x' && buf[i + j] != bytes[j]) { hit = false; break; }
            }
            if (hit) return i;
        }
        return SIZE_MAX;
    }
}
