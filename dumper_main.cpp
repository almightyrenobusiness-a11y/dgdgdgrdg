#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cstdint>
#include <vector>
#include <fstream>
#include "PatternScan.h"

static DWORD FindProcess(const wchar_t* name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe = { sizeof(pe) };
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do { if (_wcsicmp(pe.szExeFile, name) == 0) { pid = pe.th32ProcessID; break; } }
        while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

static bool GetModuleRange(HANDLE proc, const wchar_t* moduleName, uintptr_t& base, size_t& size) {
    HMODULE mods[1024]; DWORD needed = 0;
    if (!EnumProcessModulesEx(proc, mods, sizeof(mods), &needed, LIST_MODULES_ALL)) return false;
    DWORD count = needed / sizeof(HMODULE);
    for (DWORD i = 0; i < count; ++i) {
        wchar_t name[MAX_PATH] = {};
        if (GetModuleBaseNameW(proc, mods[i], name, MAX_PATH)) {
            if (_wcsicmp(name, moduleName) == 0) {
                MODULEINFO mi = {};
                if (GetModuleInformation(proc, mods[i], &mi, sizeof(mi))) {
                    base = (uintptr_t)mi.lpBaseOfDll; size = mi.SizeOfImage; return true;
                }
            }
        }
    }
    return false;
}

struct DumpEntry { const char* name; const char* pattern; int dispOffset; int instrSize; uintptr_t resolved; };

int wmain() {
    wprintf(L"[*] InfernoZ offset dumper\n");
    DWORD pid = FindProcess(L"RainbowSix.exe");
    if (!pid) { wprintf(L"[!] Siege not running.\n"); getchar(); return 1; }
    wprintf(L"[+] PID: %lu\n", pid);

    HANDLE proc = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!proc) { wprintf(L"[!] OpenProcess failed (BattlEye?). LastError=%lu\n", GetLastError()); getchar(); return 1; }

    uintptr_t base = 0; size_t size = 0;
    if (!GetModuleRange(proc, L"RainbowSix.exe", base, size)) {
        wprintf(L"[!] Module range failed.\n"); CloseHandle(proc); return 1;
    }
    wprintf(L"[+] base=0x%llX size=0x%zX\n", (unsigned long long)base, size);

    std::vector<uint8_t> buf(size); SIZE_T read = 0;
    if (!ReadProcessMemory(proc, (LPCVOID)base, buf.data(), size, &read)) {
        wprintf(L"[!] RPM failed. LastError=%lu\n", GetLastError()); CloseHandle(proc); return 1;
    }

    DumpEntry entries[] = {
        { "LocalPlayer", "48 8B 05 ? ? ? ? 48 85 C0 74 ? 48 8B 80",        3, 7, 0 },
        { "EntityList",  "48 8B 1D ? ? ? ? 48 85 DB 74 ? 33 F6",           3, 7, 0 },
        { "ViewMatrix",  "48 8D 0D ? ? ? ? 48 8B D8 E8 ? ? ? ? F3 0F",     3, 7, 0 },
        { "GameManager", "48 8B 05 ? ? ? ? 48 8B 88 ? ? ? ? 48 85 C9 74",  3, 7, 0 },
    };

    for (auto& e : entries) {
        size_t hit = PatternScan::Find(buf.data(), buf.size(), e.pattern);
        if (hit == SIZE_MAX) { wprintf(L"[FAIL] %hs\n", e.name); continue; }
        int32_t disp = 0; memcpy(&disp, buf.data() + hit + e.dispOffset, 4);
        e.resolved = (base + hit + e.instrSize + disp) - base;
        wprintf(L"[OK]   %hs = 0x%llX\n", e.name, (unsigned long long)e.resolved);
    }

    std::ofstream out("Offsets_dumped.h");
    out << "// Auto-generated. Drop into Offsets.h.\n#pragma once\n#include <cstdint>\nnamespace Offsets {\n";
    for (auto& e : entries)
        out << "    inline uintptr_t " << e.name << " = 0x" << std::hex << std::uppercase << e.resolved << ";\n";
    out << "}\n";
    out.close();

    wprintf(L"[+] Wrote Offsets_dumped.h\n");
    CloseHandle(proc);
    wprintf(L"\nPress Enter..."); getchar();
    return 0;
}
