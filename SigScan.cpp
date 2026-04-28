#include "SigScan.h"
#include "Offsets.h"
#include "Memory.h"
#include <windows.h>
#include <vector>
#include <string>
#include <sstream>
#include <cstring>
#include <cctype>
#include <cstdlib>

namespace {
    bool BulkRead(uintptr_t addr, void* out, size_t size) {
        uint8_t* dst = (uint8_t*)out;
        size_t done = 0;
        while (done < size) {
            size_t chunk = (size - done >= 8) ? 8 : (size - done);
            uint64_t buf = Memory::Read<uint64_t>(addr + done);
            memcpy(dst + done, &buf, chunk);
            done += chunk;
        }
        return true;
    }
    std::string g_lastError;

    bool ParsePattern(const char* pattern, std::vector<uint8_t>& bytes, std::string& mask) {
        bytes.clear(); mask.clear();
        const char* p = pattern;
        while (*p) {
            while (*p == ' ') ++p;
            if (!*p) break;
            if (*p == '?') {
                bytes.push_back(0); mask.push_back('?');
                ++p; if (*p == '?') ++p;
            } else {
                if (!isxdigit((unsigned char)p[0]) || !isxdigit((unsigned char)p[1])) return false;
                char hex[3] = { p[0], p[1], 0 };
                bytes.push_back((uint8_t)strtoul(hex, nullptr, 16));
                mask.push_back('x');
                p += 2;
            }
        }
        return !bytes.empty();
    }

    size_t ScanBuffer(const uint8_t* buf, size_t bufSize,
                      const std::vector<uint8_t>& bytes, const std::string& mask) {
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

namespace SigScan {
    const std::string& LastError() { return g_lastError; }

    uintptr_t Find(uintptr_t moduleBase, size_t moduleSize, const char* pattern) {
        std::vector<uint8_t> bytes; std::string mask;
        if (!ParsePattern(pattern, bytes, mask)) { g_lastError = "bad pattern"; return 0; }
        constexpr size_t CHUNK = 64 * 1024;
        std::vector<uint8_t> buf(CHUNK + bytes.size());
        for (size_t off = 0; off < moduleSize; off += CHUNK) {
            size_t toRead = (off + CHUNK + bytes.size() <= moduleSize)
                            ? CHUNK + bytes.size() : moduleSize - off;
            BulkRead(moduleBase + off, buf.data(), toRead);
            size_t hit = ScanBuffer(buf.data(), toRead, bytes, mask);
            if (hit != SIZE_MAX) return moduleBase + off + hit;
        }
        return 0;
    }

    uintptr_t FindRipRelative(uintptr_t moduleBase, size_t moduleSize,
                              const char* pattern, int dispOffset, int instrSize) {
        uintptr_t hit = Find(moduleBase, moduleSize, pattern);
        if (!hit) return 0;
        int32_t disp = Memory::Read<int32_t>(hit + dispOffset);
        return hit + instrSize + disp;
    }

    struct PatternEntry {
        const char* name; const char* pattern;
        int dispOffset; int instrSize;
        uintptr_t* target; bool critical;
    };

    static PatternEntry g_patterns[] = {
        { "LocalPlayer", "48 8B 05 ? ? ? ? 48 85 C0 74 ? 48 8B 80",        3, 7, &Offsets::LocalPlayer, true  },
        { "EntityList",  "48 8B 1D ? ? ? ? 48 85 DB 74 ? 33 F6",           3, 7, &Offsets::EntityList,  true  },
        { "ViewMatrix",  "48 8D 0D ? ? ? ? 48 8B D8 E8 ? ? ? ? F3 0F",     3, 7, &Offsets::ViewMatrix,  true  },
        { "GameManager", "48 8B 05 ? ? ? ? 48 8B 88 ? ? ? ? 48 85 C9 74",  3, 7, &Offsets::GameManager, false },
    };

    bool ResolveAll() {
        g_lastError.clear();
        uintptr_t base = Memory::baseAddr;
        size_t size = Memory::baseSize;
        if (!base || !size) { g_lastError = "Memory not attached"; return false; }
        std::ostringstream errs;
        bool ok = true;
        for (auto& p : g_patterns) {
            uintptr_t resolved = (p.instrSize == 0)
                ? Find(base, size, p.pattern)
                : FindRipRelative(base, size, p.pattern, p.dispOffset, p.instrSize);
            if (!resolved) {
                errs << "[FAIL] " << p.name << "\n";
                if (p.critical) ok = false;
            } else {
                *p.target = resolved - base;
            }
        }
        if (!errs.str().empty()) g_lastError = errs.str();
        return ok;
    }
}
