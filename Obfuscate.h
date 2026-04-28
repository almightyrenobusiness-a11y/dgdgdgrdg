// Compile-time XOR string obfuscation.
// Usage:  const char* s = OBF("RainbowSix.exe");
//         const wchar_t* w = OBFW(L"RainbowSix.exe");
//
// Strings are stored XOR'd in the binary and decrypted into a
// static buffer at point of use, so a strings dump never sees them.
#pragma once
#include <cstddef>

namespace obf {

constexpr unsigned char kKey = 0x5A;

template<size_t N>
struct XStr {
    char buf[N];
    constexpr XStr(const char (&s)[N]) : buf{} {
        for (size_t i = 0; i < N; ++i) buf[i] = s[i] ^ kKey;
    }
    const char* get() const {
        static thread_local char out[N];
        for (size_t i = 0; i < N; ++i) out[i] = buf[i] ^ kKey;
        return out;
    }
};

template<size_t N>
struct XWStr {
    wchar_t buf[N];
    constexpr XWStr(const wchar_t (&s)[N]) : buf{} {
        for (size_t i = 0; i < N; ++i) buf[i] = (wchar_t)(s[i] ^ kKey);
    }
    const wchar_t* get() const {
        static thread_local wchar_t out[N];
        for (size_t i = 0; i < N; ++i) out[i] = (wchar_t)(buf[i] ^ kKey);
        return out;
    }
};

} // namespace obf

#define OBF(s)  ([]{ constexpr obf::XStr  v(s); return v; }().get())
#define OBFW(s) ([]{ constexpr obf::XWStr v(s); return v; }().get())
