#include "imgui.h"
#include "Entity.h"
#include "Config.h"
#include "Vector.h"
#include <vector>
#include <chrono>

// Optional gadget container — populate from your dumper / scan in main.cpp
struct Gadget {
    Vec3        position;
    std::string name;
    int         team;
};
extern std::vector<Gadget> g_gadgets;
extern Entity              g_local;
extern Matrix4x4           g_view;
extern int                 g_screenW, g_screenH;

static auto g_lastHit = std::chrono::steady_clock::now() - std::chrono::seconds(10);

void TriggerHitMarker() {
    g_lastHit = std::chrono::steady_clock::now();
}

void RenderMisc() {
    ImDrawList* draw = ImGui::GetBackgroundDrawList();

    if (g_cfg.gadgetEsp) {
        for (auto& g : g_gadgets) {
            Vec2 sp;
            if (!WorldToScreen(g.position, sp, g_view, g_screenW, g_screenH)) continue;
            ImU32 col = (g.team == g_local.team) ? IM_COL32(80, 200, 255, 220) : IM_COL32(255, 180, 80, 220);
            draw->AddCircleFilled({sp.x, sp.y}, 3.0f, col);
            draw->AddText({sp.x + 5, sp.y - 6}, col, g.name.c_str());
        }
    }

    if (g_cfg.hitMarker) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - g_lastHit).count();
        if (elapsed < 250) {
            float cx = g_screenW * 0.5f, cy = g_screenH * 0.5f;
            int   alpha = (int)(255 * (1.0f - elapsed / 250.0f));
            ImU32 col = IM_COL32(255, 255, 255, alpha);
            draw->AddLine({cx - 10, cy - 10}, {cx - 4, cy - 4}, col, 2.0f);
            draw->AddLine({cx + 10, cy - 10}, {cx + 4, cy - 4}, col, 2.0f);
            draw->AddLine({cx - 10, cy + 10}, {cx - 4, cy + 4}, col, 2.0f);
            draw->AddLine({cx + 10, cy + 10}, {cx + 4, cy + 4}, col, 2.0f);
        }
    }
}
