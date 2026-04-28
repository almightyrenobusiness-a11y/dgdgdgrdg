#include "Spectator.h"
#include "Memory.h"
#include "Offsets.h"
#include "Entity.h"
#include "Config.h"
#include <chrono>
#include <vector>

extern Entity              g_local;
extern std::vector<Entity> g_entities;

namespace spec {

namespace {
    int  s_lastKillCount    = -1;
    int  s_enemySpectators  = 0;
    bool s_localDead        = false;
    std::chrono::steady_clock::time_point s_killcamUntil =
        std::chrono::steady_clock::now() - std::chrono::seconds(10);
}

void NotifyKillEvent(int newCount) {
    s_lastKillCount = newCount;
    s_killcamUntil  = std::chrono::steady_clock::now() +
                      std::chrono::milliseconds((int)(g_cfg.killcamGraceSec * 1000));
}

bool InKillcamGrace() {
    if (!g_cfg.killcamGate) return false;
    return std::chrono::steady_clock::now() < s_killcamUntil;
}

bool LocalDead() { return s_localDead; }
int  EnemySpectatorCount() { return s_enemySpectators; }

void OnFrameUpdate() {
    if (!g_local.pawn) return;

    // 1. Death state
    s_localDead = !g_local.Alive();

    // 2. Kill counter polling -- delta triggers killcam grace
    if (g_cfg.killcamGate) {
        int kc = Memory::Read<int>(g_local.pawn + Offsets::LocalKillCount);
        if (s_lastKillCount < 0) s_lastKillCount = kc;
        else if (kc > s_lastKillCount) NotifyKillEvent(kc);
        s_lastKillCount = kc;
    }

    // 3. Enemy spectator count: walk pawns, count enemies whose
    //    SpectatorTargetId points at any teammate (or at us specifically).
    s_enemySpectators = 0;
    if (!g_cfg.spectatorGate) return;

    for (auto& e : g_entities) {
        if (!e.pawn) continue;
        if (e.team == g_local.team) continue;          // teammate
        // SpectatorCount on the pawn is "how many people are spectating this pawn".
        // We want to know if any ENEMY is spectating someone -- so we read each
        // enemy pawn's "currently spectating who" target. Non-zero = they're in spec mode.
        uint64_t target = Memory::Read<uint64_t>(e.pawn + Offsets::Entity::SpectatorTargetId);
        if (target) ++s_enemySpectators;
    }
}

bool ShouldSuppress() {
    if (g_cfg.disableWhileDead && s_localDead) return true;
    if (InKillcamGrace())                      return true;
    if (g_cfg.spectatorGate && s_enemySpectators > 0) return true;
    return false;
}

} // namespace spec
