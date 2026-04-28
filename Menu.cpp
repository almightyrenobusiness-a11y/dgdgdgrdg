#include "imgui.h"
#include "Config.h"
#include "Spectator.h"

static const char* kBoneNames[] = {
    "Pelvis","LHip","LKnee","LAnkle","RHip","RKnee",
    "Chest","Neck","Head","?","?",
    "LShoulder","LElbow","LWrist","RShoulder","RElbow","RWrist","RAnkle"
};
static const char* kKeyNames[] = { "Mouse4","Mouse5","Shift","Alt","Ctrl","C","V" };
static const int   kKeyVals[]  = { VK_XBUTTON1, VK_XBUTTON2, VK_SHIFT, VK_MENU, VK_CONTROL, 'C', 'V' };
static const char* kPresets[]  = { "Rank-Safe", "Casual", "Rage" };

static int FindKeyIdx(int vk) {
    for (int i = 0; i < (int)(sizeof(kKeyVals)/sizeof(kKeyVals[0])); ++i)
        if (kKeyVals[i] == vk) return i;
    return 1;
}

void RenderMenu() {
    if (!g_cfg.menuOpen) return;

    ImGui::SetNextWindowSize({440, 560}, ImGuiCond_FirstUseEver);
    ImGui::Begin("InfernoZ", &g_cfg.menuOpen);

    int preset = g_cfg.preset;
    if (ImGui::Combo("Preset", &preset, kPresets, IM_ARRAYSIZE(kPresets)))
        ApplyPreset(preset);
    ImGui::TextColored({0.6f, 0.9f, 1.0f, 1.0f}, "Tip: Rank-Safe = behavior-invisible.");

    ImGui::Separator();

    if (ImGui::BeginTabBar("##tabs")) {
        if (ImGui::BeginTabItem("ESP")) {
            ImGui::Checkbox("Enable",            &g_cfg.espEnabled);
            ImGui::Checkbox("Visible enemies only", &g_cfg.espVisibleOnly);
            ImGui::Checkbox("Dim occluded",      &g_cfg.espOcclusionDim);
            ImGui::Separator();
            ImGui::Checkbox("Box",               &g_cfg.espBox);
            ImGui::Checkbox("Skeleton",          &g_cfg.espSkeleton);
            ImGui::Checkbox("Head dot",          &g_cfg.espHeadDot);
            ImGui::Checkbox("Name",              &g_cfg.espName);
            ImGui::Checkbox("Operator",          &g_cfg.espOperator);
            ImGui::Checkbox("Health bar",        &g_cfg.espHealthBar);
            ImGui::Checkbox("Health text",       &g_cfg.espHealthText);
            ImGui::Checkbox("Distance",          &g_cfg.espDistance);
            ImGui::Checkbox("Team check",        &g_cfg.espTeamCheck);
            ImGui::Separator();
            ImGui::Checkbox("Tracer top",        &g_cfg.espLineTop);  ImGui::SameLine();
            ImGui::Checkbox("center",            &g_cfg.espLineCenter); ImGui::SameLine();
            ImGui::Checkbox("bottom",            &g_cfg.espLineBottom);
            ImGui::SliderFloat("Max distance (m)", &g_cfg.espMaxDistance, 10.0f, 500.0f, "%.0f");
            ImGui::SliderInt  ("Alpha",          &g_cfg.espAlpha, 60, 255);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Aimbot")) {
            ImGui::Checkbox("Enable",                 &g_cfg.aimEnabled);
            ImGui::Checkbox("Visible-only",           &g_cfg.aimVisibleOnly);
            ImGui::Checkbox("Only when firing",       &g_cfg.aimRequireFire);
            ImGui::Checkbox("Draw FOV",               &g_cfg.drawFov);
            ImGui::Checkbox("Target marker",          &g_cfg.drawTargetMarker);
            ImGui::SliderFloat("FOV (deg)",           &g_cfg.aimFov, 1.0f, 30.0f, "%.1f");
            ImGui::SliderFloat("Smoothing",           &g_cfg.aimSmoothing, 1.0f, 20.0f, "%.1f");
            ImGui::SliderFloat("Max angular vel",     &g_cfg.aimMaxDegPerSec, 200.0f, 2400.0f, "%.0f deg/s");

            int keyIdx = FindKeyIdx(g_cfg.aimKey);
            if (ImGui::Combo("Activation key", &keyIdx, kKeyNames, IM_ARRAYSIZE(kKeyNames)))
                g_cfg.aimKey = kKeyVals[keyIdx];

            int boneIdx = g_cfg.aimBone;
            if (ImGui::Combo("Hitbox", &boneIdx, kBoneNames, IM_ARRAYSIZE(kBoneNames)))
                g_cfg.aimBone = boneIdx;

            ImGui::Separator();
            ImGui::TextWrapped("Humanizer is always ON: Bezier path + reaction delay (~120ms).");
            ImGui::TextWrapped("For ranked, keep FOV <= 4 deg, hitbox = Chest, max ang vel <= 800.");
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Misc")) {
            ImGui::Checkbox("Static crosshair",   &g_cfg.staticCrosshair);
            ImGui::Checkbox("Hit damage marker",  &g_cfg.hitMarker);
            ImGui::Checkbox("Gadget ESP",         &g_cfg.gadgetEsp);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Safety")) {
            ImGui::Checkbox("Disable when enemy spectates", &g_cfg.spectatorGate);
            ImGui::Checkbox("Killcam grace period",         &g_cfg.killcamGate);
            ImGui::SliderFloat("Killcam grace (sec)",       &g_cfg.killcamGraceSec, 1.0f, 6.0f, "%.1f");
            ImGui::Checkbox("Disable while dead",           &g_cfg.disableWhileDead);
            ImGui::Separator();
            ImGui::TextColored({0.7f, 1.0f, 0.7f, 1.0f},
                "Live status:");
            ImGui::Text("  Enemy spectators : %d", spec::EnemySpectatorCount());
            ImGui::Text("  Killcam grace    : %s", spec::InKillcamGrace() ? "ACTIVE (silenced)" : "ready");
            ImGui::Text("  Local alive      : %s", spec::LocalDead() ? "no (silenced)" : "yes");
            ImGui::Text("  Suppressed now   : %s", spec::ShouldSuppress() ? "YES" : "no");
            ImGui::Separator();
            ImGui::TextWrapped(
                "Killcam grace = aimbot OFF for N seconds after every kill. "
                "This is when the player you killed is reviewing your POV. "
                "Single biggest defense against video-evidence reports.");
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Recoil")) {
            ImGui::Checkbox("Enable recoil control", &g_cfg.recoilEnabled);
            ImGui::SliderFloat("Strength %",         &g_cfg.recoilStrength, 0.0f, 100.0f, "%.0f");
            ImGui::SliderInt  ("Skip first N rounds", &g_cfg.recoilSkipShots, 0, 6);
            ImGui::Checkbox("Horizontal drift jitter", &g_cfg.recoilHorizDrift);
            ImGui::Separator();
            ImGui::TextWrapped(
                "60-75%% looks human and gives noticeable advantage. "
                "100%% is robot-perfect = flagable. Skip first 2-3 rounds, "
                "real players don't compensate from shot 1.");
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("About")) {
            ImGui::TextWrapped("InfernoZ -- rank-safe build.");
            ImGui::TextWrapped("Press INSERT to toggle this menu.");
            ImGui::TextWrapped("Read docs/RANK-SAFE-GUIDE.md before queueing ranked.");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}
