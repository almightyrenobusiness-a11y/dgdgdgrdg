#include "imgui.h"
#include "Entity.h"
#include "Config.h"
#include "Vector.h"
#include "Visibility.h"
#include <vector>
#include <cstdio>
#include <utility>

extern std::vector<Entity> g_entities;
extern Entity              g_local;
extern Matrix4x4           g_view;
extern int                 g_screenW, g_screenH;

static const std::pair<int,int> kSkeletonLinks[] = {
    {Offsets::Bones::Head,      Offsets::Bones::Neck},
    {Offsets::Bones::Neck,      Offsets::Bones::Chest},
    {Offsets::Bones::Chest,     Offsets::Bones::Pelvis},
    {Offsets::Bones::Chest,     Offsets::Bones::LShoulder},
    {Offsets::Bones::LShoulder, Offsets::Bones::LElbow},
    {Offsets::Bones::LElbow,    Offsets::Bones::LWrist},
    {Offsets::Bones::Chest,     Offsets::Bones::RShoulder},
    {Offsets::Bones::RShoulder, Offsets::Bones::RElbow},
    {Offsets::Bones::RElbow,    Offsets::Bones::RWrist},
    {Offsets::Bones::Pelvis,    Offsets::Bones::LHip},
    {Offsets::Bones::LHip,      Offsets::Bones::LKnee},
    {Offsets::Bones::LKnee,     Offsets::Bones::LAnkle},
    {Offsets::Bones::Pelvis,    Offsets::Bones::RHip},
    {Offsets::Bones::RHip,      Offsets::Bones::RKnee},
    {Offsets::Bones::RKnee,     Offsets::Bones::RAnkle},
};

static ImU32 HealthColor(int hp, int maxHp, int alpha) {
    if (maxHp <= 0) maxHp = 100;
    float r = 1.0f - (float)hp / maxHp;
    float g = (float)hp / maxHp;
    return ImColor(r, g, 0.0f, alpha / 255.0f);
}

void RenderESP() {
    if (!g_cfg.espEnabled) return;
    ImDrawList* draw = ImGui::GetBackgroundDrawList();

    for (auto& e : g_entities) {
        if (!e.Alive()) continue;
        if (g_cfg.espTeamCheck && !e.Enemy(g_local.team)) continue;

        float dist = g_local.position.Distance(e.position) * 0.01f;
        if (dist > g_cfg.espMaxDistance) continue;

        bool visible = vis::IsVisible(e, Offsets::Bones::Chest);
        if (g_cfg.espVisibleOnly && !visible) continue;

        int alpha = g_cfg.espAlpha;
        if (g_cfg.espOcclusionDim && !visible) alpha = (int)(alpha * 0.35f);

        Vec2 head, feet;
        if (!WorldToScreen(e.bones[Offsets::Bones::Head].pos,   head, g_view, g_screenW, g_screenH)) continue;
        if (!WorldToScreen(e.bones[Offsets::Bones::LAnkle].pos, feet, g_view, g_screenW, g_screenH)) continue;

        float boxH = feet.y - head.y;
        float boxW = boxH * 0.45f;
        float left = head.x - boxW * 0.5f;
        float top  = head.y - boxH * 0.08f;

        // Color shifts: cyan if visible, red-dim if occluded.
        ImU32 col = visible ? IM_COL32(60, 220, 255, alpha) : IM_COL32(220, 80, 80, alpha);

        if (g_cfg.espBox) {
            draw->AddRect({left - 1, top - 1}, {left + boxW + 1, top + boxH + 1},
                          IM_COL32(0,0,0,(int)(alpha * 0.7f)), 0, 0, 2.4f);
            draw->AddRect({left, top}, {left + boxW, top + boxH}, col, 0, 0, 1.4f);
        }

        if (g_cfg.espLineTop)
            draw->AddLine({(float)g_screenW * 0.5f, 0}, {head.x, top}, col, 1.2f);
        if (g_cfg.espLineCenter)
            draw->AddLine({(float)g_screenW * 0.5f, (float)g_screenH * 0.5f}, {head.x, head.y}, col, 1.2f);
        if (g_cfg.espLineBottom)
            draw->AddLine({(float)g_screenW * 0.5f, (float)g_screenH}, {head.x, feet.y}, col, 1.2f);

        if (g_cfg.espSkeleton) {
            for (auto& link : kSkeletonLinks) {
                Vec2 a, b;
                if (WorldToScreen(e.bones[link.first].pos,  a, g_view, g_screenW, g_screenH) &&
                    WorldToScreen(e.bones[link.second].pos, b, g_view, g_screenW, g_screenH))
                    draw->AddLine({a.x, a.y}, {b.x, b.y}, IM_COL32(255,255,255,(int)(alpha*0.85f)), 1.0f);
            }
        }

        if (g_cfg.espHeadDot)
            draw->AddCircleFilled({head.x, head.y - 4}, 2.5f, IM_COL32(0, 200, 255, alpha));

        if (g_cfg.espHealthBar) {
            float pct = (float)e.health / (e.maxHealth ? e.maxHealth : 100);
            if (pct < 0) pct = 0; if (pct > 1) pct = 1;
            float barH = boxH * pct;
            draw->AddRectFilled({left - 6, top}, {left - 2, top + boxH}, IM_COL32(0,0,0,(int)(alpha*0.7f)));
            draw->AddRectFilled({left - 6, top + (boxH - barH)}, {left - 2, top + boxH},
                                HealthColor(e.health, e.maxHealth, alpha));
        }

        char buf[64];
        float textY = top + boxH + 2;

        if (g_cfg.espName)
            draw->AddText({left, top - 14}, IM_COL32(255,255,255,alpha), e.opName.c_str());

        if (g_cfg.espHealthText) {
            std::snprintf(buf, sizeof(buf), "HP %d", e.health);
            draw->AddText({left, textY}, IM_COL32(255,255,255,alpha), buf);
            textY += 14;
        }
        if (g_cfg.espOperator && !e.opName.empty()) {
            draw->AddText({left, textY}, IM_COL32(200, 200, 255, alpha), e.opName.c_str());
            textY += 14;
        }
        if (g_cfg.espDistance) {
            std::snprintf(buf, sizeof(buf), "%.0fm", dist);
            draw->AddText({left, textY}, IM_COL32(180,180,180,alpha), buf);
        }
    }
}
