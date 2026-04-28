#include "Memory.h"
#include "Syscalls.h"
#include "Obfuscate.h"
#include "Ioctl.h"
#include <winternl.h>
#include <TlHelp32.h>
#include <vector>
#include <random>
#include <thread>
#include <chrono>
#include <algorithm>

uint32_t  Memory::pid      = 0;
uintptr_t Memory::baseAddr = 0;
uintptr_t Memory::baseSize = 0;

static HANDLE g_drv = INVALID_HANDLE_VALUE;

// Random pacing jitter so our IOCTL frequency doesn't form a clean periodic
// signal that BE's user-mode telemetry could fingerprint.
static thread_local std::mt19937 g_rng{ std::random_device{}() };
static void Pace() {
    std::uniform_int_distribution<int> d(0, 350);
    int us = d(g_rng);
    if (us > 250) std::this_thread::sleep_for(std::chrono::microseconds(us));
}

static NTSTATUS OpenDosDevice(const wchar_t* path, HANDLE* out) {
    UNICODE_STRING us;
    RtlInitUnicodeString(&us, path);
    OBJECT_ATTRIBUTES oa;
    InitializeObjectAttributes(&oa, &us, OBJ_CASE_INSENSITIVE, nullptr, nullptr);
    IO_STATUS_BLOCK iosb{};
    return sc::NtCreateFile_Direct(
        out, GENERIC_READ | GENERIC_WRITE | SYNCHRONIZE, &oa, &iosb,
        nullptr, FILE_ATTRIBUTE_NORMAL, 0, FILE_OPEN,
        FILE_NON_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT, nullptr, 0);
}

static bool Ioctl(ULONG code, void* in, ULONG inLen, void* out, ULONG outLen, ULONG* retLen) {
    if (g_drv == INVALID_HANDLE_VALUE) return false;
    IO_STATUS_BLOCK iosb{};
    NTSTATUS st = sc::NtDeviceIoControlFile_Direct(
        g_drv, nullptr, nullptr, nullptr, &iosb, code,
        in, inLen, out, outLen);
    if (retLen) *retLen = (ULONG)iosb.Information;
    return NT_SUCCESS(st);
}

bool Memory::Open() {
    if (!sc::Init()) return false;
    // \\??\\inx_4f2a (NT path; symlink set up by driver as \DosDevices\inx_4f2a)
    if (!NT_SUCCESS(OpenDosDevice(OBFW(L"\\??\\inx_4f2a"), &g_drv))) return false;

    ULONG ret = 0;
    return Ioctl(IOCTL_INX_PING, nullptr, 0, nullptr, 0, &ret);
}

void Memory::Close() {
    if (g_drv != INVALID_HANDLE_VALUE) {
        sc::NtClose_Direct(g_drv);
        g_drv = INVALID_HANDLE_VALUE;
    }
}

bool Memory::Attach(uint32_t targetPid) {
    INX_ATTACH_REQ req{}; req.pid = targetPid;
    ULONG ret = 0;
    bool ok = Ioctl(IOCTL_INX_ATTACH, &req, sizeof(req), nullptr, 0, &ret);
    if (ok) pid = targetPid;
    return ok;
}

bool Memory::ResolveBase(const wchar_t* moduleName) {
    INX_BASE_REQ req{};
    wcsncpy_s(req.module, moduleName, _TRUNCATE);
    INX_BASE_RESP resp{};
    ULONG ret = 0;
    if (!Ioctl(IOCTL_INX_BASE, &req, sizeof(req), &resp, sizeof(resp), &ret)) return false;
    if (ret < sizeof(resp)) return false;
    baseAddr = (uintptr_t)resp.base;
    baseSize = (uintptr_t)resp.size;
    return baseAddr != 0;
}

bool Memory::ReadRaw(uintptr_t addr, void* out, size_t size) {
    if (size > INX_MAX_RW || g_drv == INVALID_HANDLE_VALUE) return false;
    Pace();
    INX_RW_REQ req{}; req.address = addr; req.size = (uint32_t)size;
    std::vector<uint8_t> buf((std::max)((size_t)sizeof(req), size));
    memcpy(buf.data(), &req, sizeof(req));
    ULONG ret = 0;
    if (!Ioctl(IOCTL_INX_READ, buf.data(), (ULONG)buf.size(),
                                buf.data(), (ULONG)buf.size(), &ret)) return false;
    if (ret < size) return false;
    memcpy(out, buf.data(), size);
    return true;
}

bool Memory::WriteRaw(uintptr_t addr, const void* in, size_t size) {
    if (size > INX_MAX_RW || g_drv == INVALID_HANDLE_VALUE) return false;
    Pace();
    std::vector<uint8_t> buf(sizeof(INX_RW_REQ) + size);
    auto* req = (INX_RW_REQ*)buf.data();
    req->address = addr; req->size = (uint32_t)size;
    memcpy(buf.data() + sizeof(INX_RW_REQ), in, size);
    ULONG ret = 0;
    return Ioctl(IOCTL_INX_WRITE, buf.data(), (ULONG)buf.size(), nullptr, 0, &ret);
}

std::string Memory::ReadString(uintptr_t addr, size_t maxLen) {
    char tmp[256]{};
    size_t toRead = (std::min)(maxLen, sizeof(tmp) - 1);
    ReadRaw(addr, tmp, toRead);
    tmp[sizeof(tmp) - 1] = 0;
    return std::string(tmp);
}

uint32_t Memory::FindPid(const wchar_t* exeName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{ sizeof(pe) };
    uint32_t found = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (!_wcsicmp(pe.szExeFile, exeName)) { found = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}
