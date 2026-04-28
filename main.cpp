#include "SigScan.h"
// InfernoX -- hardened external overlay entry point.
//
// Boot sequence:
//   1. HWID gate
//   2. Resolve dynamic APIs (no OpenProcess / RPM in IAT)
//   3. Open driver handle (\\.\inx_4f2a)
//   4. Wait for game, attach via driver IOCTL, resolve module base
//   5. Start overlay loop

#include <Windows.h>
#include <vector>
#include <thread>
#include <chrono>
#include "Memory.h"
#include "Offsets.h"
#include "Entity.h"
#include "Config.h"
#include "Vector.h"
#include "Obfuscate.h"
#include "HWID.h"
#include "DynApi.h"
#include "Spectator.h"
#include "Recoil.h"

bool                 g_running = true;
std::vector<Entity>  g_entities;
Entity               g_local;
Matrix4x4            g_view{};

struct Gadget;
std::vector<Gadget>  g_gadgets;

extern void RunAimbot();
extern int  RunOverlay(HINSTANCE);

void Tick() {
    if (!Memory::baseAddr) return;

    g_view = Memory::Read<Matrix4x4>(Memory::baseAddr + Offsets::ViewMatrix);

    uintptr_t local = Memory::Read<uintptr_t>(Memory::baseAddr + Offsets::LocalPlayer);
    if (local) g_local.Read(local);

    g_entities.clear();
    uintptr_t list = Memory::Read<uintptr_t>(Memory::baseAddr + Offsets::EntityList);
    if (list) {
        for (int i = 0; i < 64; ++i) {
            uintptr_t entAddr = Memory::Read<uintptr_t>(list + i * 0x8);
            if (!entAddr || entAddr == g_local.address) continue;
            Entity e;
            if (e.Read(entAddr) && e.pawn) g_entities.push_back(e);
        }
    }

    spec::OnFrameUpdate();
    recoil::Tick();
    RunAimbot();
}

int APIENTRY wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    SetProcessDPIAware();

    // 1. HWID lock
    auto myId = hwid::Compute();
    if (!hwid::IsAllowed(myId)) return 1;

    // 2. Dyn-API resolution
    if (!dynapi::Init()) return 2;

    // 3. Driver
    if (!Memory::Open()) {
        // Driver not loaded -- bail. Caller should map the .sys first.
        return 3;
    }

    // 4. Wait for game, attach, resolve base
    const wchar_t* exe = OBFW(L"RainbowSix.exe");
    while (g_running) {
        uint32_t pid = Memory::FindPid(exe);
        if (pid && Memory::Attach(pid)) {
            // hold a copy of the name -- OBFW() returns a thread_local buffer
            std::wstring exeCopy = exe;
            for (int i = 0; i < 30; ++i) {
                if (Memory::ResolveBase(exeCopy.c_str())) break;
    if (!SigScan::ResolveAll()) { OutputDebugStringA(SigScan::LastError().c_str()); }
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
            if (Memory::baseAddr) break;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    // 5. Run overlay
    int rc = RunOverlay(hInst);

    Memory::Close();
    return rc;
}
