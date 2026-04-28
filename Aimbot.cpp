#include <Windows.h>
#include <vector>
#include <cmath>
#include "imgui.h"
#include "Entity.h"
#include "Config.h"
#include "Vector.h"
#include "Visibility.h"
#include "Humanizer.h"
#include "Spectator.h"

extern std::vector<Entity> g_entities;
extern Entity              g_local;
extern Matrix4x4           g_view;
extern int                 g_screenW, g_screenH;

static Entity*  g_currentTarget = nullptr;
static uint64_t g_targetId      = 0;

static Entity* FindTarget() {
    Vec2 center = { g_screenW * 0.5f, g_screenH * 0.5f };
    Entity* best = nullptr;
    float bestDist = g_cfg.aimFov * (g_screenW / 90.0f);

    for (auto& e : g_entities) {
        if (!e.Alive() || !e.Enemy(g_local.team)) continue;
        if (g_cfg.aimVisibleOnly && !vis::IsVisible(e, g_cfg.aimBone)) continue;
        Vec2 sp;
        if (!WorldToScreen(e.bones[g_cfg.aimBone].pos, sp, g_view, g_screenW, g_screenH)) continue;
        float dx = sp.x - center.x, dy = sp.y - center.y;
        float d = std::sqrt(dx*dx + dy*dy);
        if (d < bestDist) { bestDist = d; best = &e; }
    }
    return best;
}

static void MoveMouseRel(float dx, float dy) {
    INPUT in{};
    in.type        = INPUT_MOUSE;
    in.mi.dx       = (LONG)dx;
    in.mi.dy       = (LONG)dy;
    in.mi.dwFlags  = MOUSEEVENTF_MOVE;
    SendInput(1, &in, sizeof(INPUT));
}

void RunAimbot() {
    if (!g_cfg.aimEnabled) { g_currentTarget = nullptr; humanizer::Reset(); return; }
    if (spec::ShouldSuppress()) { g_currentTarget = nullptr; humanizer::Reset(); return; }
    bool keyHeld = (GetAsyncKeyState(g_cfg.aimKey) & 0x8000) != 0;
    bool firing  = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    if (g_cfg.aimRequireFire && !firing) keyHeld = false;
    if (!keyHeld) { g_currentTarget = nullptr; humanizer::Reset(); return; }

    Entity* tgt = FindTarget();
    if (!tgt) {
        humanizer::NotifyVisibilityLost();
        g_currentTarget = nullptr;
        return;
    }

    Vec2 sp;
    if (!WorldToScreen(tgt->bones[g_cfg.aimBone].pos, sp, g_view, g_screenW, g_screenH))
        return;

    Vec2 cursor = { g_screenW * 0.5f, g_screenH * 0.5f };

    // New target -> begin a humanized path. Same target -> continue stepping.
    if (tgt != g_currentTarget) {
        humanizer::Begin(cursor, sp);
        g_currentTarget = tgt;
    }
    if (!humanizer::ReactionElapsed()) return;
    if (!humanizer::Active()) return;

    Vec2 next = humanizer::Step(0.0f);
    float dx = next.x - cursor.x;
    float dy = next.y - cursor.y;

    // Apply angular velocity cap.
    float maxStep = humanizer::CurrentMaxStepPx();
    float mag = std::sqrt(dx*dx + dy*dy);
    if (mag > maxStep) {
        dx = dx * (maxStep / mag);
        dy = dy * (maxStep / mag);
    }

    // Final smoothing on top -- divides per-frame delivery.
    float smooth = (std::max)(1.0f, g_cfg.aimSmoothing);
    MoveMouseRel(dx / smooth, dy / smooth);
}

void RenderAimOverlay() {
    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    if (g_cfg.drawFov) {
        float radius = g_cfg.aimFov * (g_screenW / 90.0f);
        draw->AddCircle({ g_screenW * 0.5f, g_screenH * 0.5f }, radius,
                        IM_COL32(255,255,255,160), 64, 1.2f);
    }
    if (g_cfg.drawTargetMarker && g_currentTarget) {
        Vec2 sp;
        if (WorldToScreen(g_currentTarget->bones[g_cfg.aimBone].pos, sp, g_view, g_screenW, g_screenH))
            draw->AddCircleFilled({sp.x, sp.y}, 3.5f, IM_COL32(0, 255, 120, 255));
    }
    if (g_cfg.staticCrosshair) {
        float cx = g_screenW * 0.5f, cy = g_screenH * 0.5f;
        draw->AddLine({cx - 6, cy}, {cx + 6, cy}, IM_COL32(0, 255, 0, 255), 1.4f);
        draw->AddLine({cx, cy - 6}, {cx, cy + 6}, IM_COL32(0, 255, 0, 255), 1.4f);
    }
}
