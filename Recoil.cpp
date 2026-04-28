#include "Recoil.h"
#include "Memory.h"
#include "Offsets.h"
#include "Entity.h"
#include "Config.h"
#include <Windows.h>
#include <random>
#include <chrono>
#include <unordered_map>

extern Entity g_local;

namespace recoil {

namespace {

std::mt19937 rng{ std::random_device{}() };

uint32_t s_lastWeaponId = 0;
int      s_shotCount    = 0;
bool     s_wasFiring    = false;
std::chrono::steady_clock::time_point s_lastShot;

float gauss(float m, float s) { std::normal_distribution<float> d(m,s); return d(rng); }

// Generic profiles. Tune per weapon by extending the map.
const Profile kAR_default   = { 1.4f, 6, 0.4f, 90.0f  };  // ~666 RPM
const Profile kLMG_default  = { 1.8f, 4, 0.7f, 80.0f  };
const Profile kSMG_default  = { 1.1f, 5, 0.5f, 70.0f  };
const Profile kDMR_default  = { 2.6f, 99, 0.0f, 220.0f };  // semi
const Profile kPistol       = { 0.0f, 99, 0.0f, 200.0f };

// weaponId -> profile. Extend this map as you ID weapons from your dumper.
const std::unordered_map<uint32_t, Profile>& Table() {
    static const std::unordered_map<uint32_t, Profile> t = {
        // examples (placeholder weapon ids -- swap for live values):
        // { 0x1A2B, kAR_default  },   // R4-C
        // { 0x4F90, kSMG_default },   // MP5
        // { 0x882C, kLMG_default },   // Tachanka LMG
    };
    return t;
}

void ApplyDelta(int dx, int dy) {
    INPUT in{};
    in.type      = INPUT_MOUSE;
    in.mi.dx     = dx;
    in.mi.dy     = dy;
    in.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &in, sizeof(INPUT));
}

} // namespace

const Profile& ProfileFor(uint32_t weaponId) {
    auto& t = Table();
    auto it = t.find(weaponId);
    if (it != t.end()) return it->second;
    return kAR_default;
}

void OnWeaponSwitch() {
    s_shotCount = 0;
    s_wasFiring = false;
}

void Tick() {
    if (!g_cfg.recoilEnabled) return;
    if (!g_local.pawn || !g_local.Alive()) { s_shotCount = 0; return; }

    bool firing = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    if (!firing) { s_wasFiring = false; s_shotCount = 0; return; }

    // Weapon ID polled to detect switches mid-mag
    uint32_t wid = Memory::Read<uint32_t>(g_local.pawn + Offsets::Entity::WeaponId);
    if (wid != s_lastWeaponId) {
        OnWeaponSwitch();
        s_lastWeaponId = wid;
    }

    auto& prof = ProfileFor(wid);

    auto now = std::chrono::steady_clock::now();
    if (!s_wasFiring) {
        s_wasFiring = true;
        s_lastShot  = now - std::chrono::milliseconds(500);  // free-fire first shot
        s_shotCount = 0;
    }

    // Use rate-of-fire timing: emit one compensation pulse per profile.intervalMs
    auto elapsed = std::chrono::duration<float, std::milli>(now - s_lastShot).count();
    if (elapsed < prof.intervalMs * 0.85f) return;
    s_lastShot = now;
    s_shotCount++;

    // Skip the first N rounds entirely
    if (s_shotCount <= g_cfg.recoilSkipShots) return;

    float strength = g_cfg.recoilStrength * 0.01f;     // 0..1
    float vert = prof.verticalPxPerShot * strength;
    // Add tiny gaussian jitter so it's not a ruler-straight pull
    vert += gauss(0.0f, 0.18f);

    float horiz = 0.0f;
    if (g_cfg.recoilHorizDrift && s_shotCount >= prof.horizDriftStartShot)
        horiz = gauss(0.0f, prof.horizDriftMag * strength);

    ApplyDelta((int)horiz, (int)vert);
}

} // namespace recoil
