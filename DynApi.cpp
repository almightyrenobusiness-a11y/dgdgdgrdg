#include "DynApi.h"
#include "Obfuscate.h"

namespace dynapi {

decltype(&CreateFileW)              pCreateFileW       = nullptr;
decltype(&DeviceIoControl)          pDeviceIoControl   = nullptr;
decltype(&CloseHandle)              pCloseHandle       = nullptr;
decltype(&GetWindowLongW)           pGetWindowLongW    = nullptr;
decltype(&SetWindowLongW)           pSetWindowLongW    = nullptr;
decltype(&SetWindowDisplayAffinity) pSetDisplayAffinity = nullptr;

// FNV-1a hash for export-name lookup -- avoids storing function name strings.
static unsigned long long fnv1a(const char* s) {
    unsigned long long h = 0xcbf29ce484222325ULL;
    while (*s) { h ^= (unsigned char)*s++; h *= 0x100000001b3ULL; }
    return h;
}

static FARPROC ResolveByHash(HMODULE mod, unsigned long long target) {
    auto base = (unsigned char*)mod;
    auto dos  = (IMAGE_DOS_HEADER*)base;
    auto nt   = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    auto exp  = (IMAGE_EXPORT_DIRECTORY*)(base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress);

    auto names    = (DWORD*)(base + exp->AddressOfNames);
    auto ordinals = (WORD*) (base + exp->AddressOfNameOrdinals);
    auto funcs    = (DWORD*)(base + exp->AddressOfFunctions);

    for (DWORD i = 0; i < exp->NumberOfNames; ++i) {
        const char* name = (const char*)(base + names[i]);
        if (fnv1a(name) == target)
            return (FARPROC)(base + funcs[ordinals[i]]);
    }
    return nullptr;
}

bool Init() {
    HMODULE k32  = GetModuleHandleW(OBFW(L"kernel32.dll"));
    HMODULE u32  = GetModuleHandleW(OBFW(L"user32.dll"));
    if (!k32 || !u32) return false;

    pCreateFileW        = (decltype(pCreateFileW))       ResolveByHash(k32, fnv1a(OBF("CreateFileW")));
    pDeviceIoControl    = (decltype(pDeviceIoControl))   ResolveByHash(k32, fnv1a(OBF("DeviceIoControl")));
    pCloseHandle        = (decltype(pCloseHandle))       ResolveByHash(k32, fnv1a(OBF("CloseHandle")));
    pGetWindowLongW     = (decltype(pGetWindowLongW))    ResolveByHash(u32, fnv1a(OBF("GetWindowLongW")));
    pSetWindowLongW     = (decltype(pSetWindowLongW))    ResolveByHash(u32, fnv1a(OBF("SetWindowLongW")));
    pSetDisplayAffinity = (decltype(pSetDisplayAffinity))ResolveByHash(u32, fnv1a(OBF("SetWindowDisplayAffinity")));

    return pCreateFileW && pDeviceIoControl && pCloseHandle && pSetDisplayAffinity;
}

} // namespace dynapi
