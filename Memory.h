#pragma once
#include <Windows.h>
#include <cstdint>
#include <string>

class Memory {
public:
    static bool      Open();           // opens \\.\inx_4f2a via dynapi
    static void      Close();
    static bool      Attach(uint32_t pid);
    static bool      ResolveBase(const wchar_t* moduleName);

    static uint32_t  pid;
    static uintptr_t baseAddr;
    static uintptr_t baseSize;

    template<typename T>
    static T Read(uintptr_t addr) {
        T val{};
        ReadRaw(addr, &val, sizeof(T));
        return val;
    }

    template<typename T>
    static bool Write(uintptr_t addr, const T& v) {
        return WriteRaw(addr, &v, sizeof(T));
    }

    static std::string ReadString(uintptr_t addr, size_t maxLen = 64);

    static uint32_t FindPid(const wchar_t* exeName);

private:
    static bool ReadRaw(uintptr_t addr, void* out, size_t size);
    static bool WriteRaw(uintptr_t addr, const void* in, size_t size);
};
