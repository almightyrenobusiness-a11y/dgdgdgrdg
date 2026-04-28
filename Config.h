#pragma once
#include <Windows.h>

struct Config {
    // ===== ESP =====
    bool  espEnabled        = true;
    bool  espBox            = true;
    bool  espLineTop        = false;
    bool  espLineCenter     = false;
    bool  espLineBottom     = false;       // tracers off by default for stealth
    bool  espSkeleton       = false;       // skeleton off in rank-safe
    bool  espName           = true;
    bool  espHeadDot        = true;
    bool  espHealthBar      = true;
    bool  espHealthText     = false;
    bool  espTeamCheck      = true;
    bool  espOperator       = true;
    bool  espDistance       = true;
    bool  espVisibleOnly    = true;        // <-- KEY: only render LOS-clear enemies
    bool  espOcclusionDim   = true;        // dim non-visible to 35% alpha if shown
    float espMaxDistance    = 60.0f;       // tighter for legit feel
    int   espAlpha          = 200;

    // ===== Aimbot (humanizer-driven) =====
    bool  aimEnabled        = true;
    int   aimKey            = VK_XBUTTON2;
    float aimFov            = 3.5f;        // small FOV; magnetic-style
    bool  drawFov           = false;       // hide circle for legit feel
    int   aimBone           = 6;           // chest, NOT head -- chest aims look human
    bool  drawTargetMarker  = false;
    bool  aimVisibleOnly    = true;        // never aim at non-visible
    bool  aimRequireFire    = false;       // only assist while firing (more legit)
    float aimMaxDegPerSec   = 700.0f;      // angular velocity cap
    float aimSmoothing      = 6.0f;        // base smoothing on top of humanizer

    // ===== Misc =====
    bool  staticCrosshair   = false;       // off -- adding visuals = more flagable
    bool  hitMarker         = false;
    bool  gadgetEsp         = true;

    // ===== Safety =====
    bool  spectatorGate     = true;
    bool  killcamGate       = true;
    float killcamGraceSec   = 3.0f;
    bool  disableWhileDead  = true;

    // ===== Recoil =====
    bool  recoilEnabled     = true;
    float recoilStrength    = 65.0f;       // 0..100
    int   recoilSkipShots   = 3;
    bool  recoilHorizDrift  = true;

    // ===== Internal =====
    bool  menuOpen          = true;
    int   menuKey           = VK_INSERT;
    int   preset            = 0;           // 0 = rank-safe, 1 = casual, 2 = rage
};

inline Config g_cfg;

// Preset application.
inline void ApplyPreset(int p) {
    g_cfg.preset = p;
    switch (p) {
    case 0:  // RANK-SAFE -- behavioral invisibility prioritized
        g_cfg.espVisibleOnly   = true;
        g_cfg.espOcclusionDim  = true;
        g_cfg.espSkeleton      = false;
        g_cfg.espLineBottom    = false;
        g_cfg.espHealthText    = false;
        g_cfg.espMaxDistance   = 60.0f;
        g_cfg.aimEnabled       = true;
        g_cfg.aimFov           = 3.5f;
        g_cfg.aimBone          = 6;
        g_cfg.aimVisibleOnly   = true;
        g_cfg.aimRequireFire   = false;
        g_cfg.aimMaxDegPerSec  = 700.0f;
        g_cfg.drawFov          = false;
        g_cfg.drawTargetMarker = false;
        g_cfg.staticCrosshair  = false;
        g_cfg.hitMarker        = false;
        g_cfg.spectatorGate    = true;
        g_cfg.killcamGate      = true;
        g_cfg.killcamGraceSec  = 3.0f;
        g_cfg.disableWhileDead = true;
        g_cfg.recoilEnabled    = true;
        g_cfg.recoilStrength   = 65.0f;
        g_cfg.recoilSkipShots  = 3;
        g_cfg.recoilHorizDrift = true;
        break;
    case 1:  // CASUAL -- a few more visuals on
        g_cfg.espVisibleOnly   = false;
        g_cfg.espOcclusionDim  = true;
        g_cfg.espSkeleton      = true;
        g_cfg.espHealthText    = true;
        g_cfg.espMaxDistance   = 120.0f;
        g_cfg.aimFov           = 6.0f;
        g_cfg.aimBone          = 8;        // head
        g_cfg.aimMaxDegPerSec  = 1100.0f;
        g_cfg.drawFov          = true;
        break;
    case 2:  // RAGE -- everything on, ban risk = high
        g_cfg.espVisibleOnly   = false;
        g_cfg.espOcclusionDim  = false;
        g_cfg.espSkeleton      = true;
        g_cfg.espLineBottom    = true;
        g_cfg.espHealthText    = true;
        g_cfg.espMaxDistance   = 500.0f;
        g_cfg.aimFov           = 15.0f;
        g_cfg.aimBone          = 8;
        g_cfg.aimMaxDegPerSec  = 99999.0f;
        g_cfg.drawFov          = true;
        g_cfg.drawTargetMarker = true;
        break;
    }
}
