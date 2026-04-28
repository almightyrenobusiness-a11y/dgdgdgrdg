#pragma once
#include <cstdint>
#include <string>

namespace SigScan {
    bool ResolveAll();
    const std::string& LastError();
    uintptr_t Find(uintptr_t moduleBase, size_t moduleSize, const char* pattern);
    uintptr_t FindRipRelative(uintptr_t moduleBase, size_t moduleSize,
                              const char* pattern, int dispOffset, int instrSize);
}
