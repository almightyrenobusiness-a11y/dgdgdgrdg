#pragma once
#include <cstdint>

// Resolved at runtime by SigScan::ResolveAll(). Defaults are zero so failed
// reads return safely. Per-entity offsets need manual updates only when
// Ubisoft reshapes the entity class (rare).

namespace Offsets {

    inline uintptr_t LocalPlayer  = 0x0;
    inline uintptr_t EntityList   = 0x0;
    inline uintptr_t ViewMatrix   = 0x0;
    inline uintptr_t GameManager  = 0x0;

    namespace Entity {
        inline uintptr_t Pawn              = 0x0080;
        inline uintptr_t BoneArray         = 0x01F0;
        inline uintptr_t Health            = 0x02C8;
        inline uintptr_t MaxHealth         = 0x02CC;
        inline uintptr_t TeamID            = 0x0314;
        inline uintptr_t OperatorName      = 0x0480;
        inline uintptr_t Position          = 0x0150;
        inline uintptr_t IsDormant         = 0x00E9;
        inline uintptr_t WeaponId          = 0x0510;
        inline uintptr_t IsFiring          = 0x05A8;
        inline uintptr_t SpectatorCount    = 0x0710;
        inline uintptr_t SpectatorTargetId = 0x0718;
    }

    inline uintptr_t LocalKillCount = 0x0040;

    namespace Bones {
        inline int Head=8, Neck=7, Chest=6, Pelvis=0;
        inline int LShoulder=11, RShoulder=14, LElbow=12, RElbow=15;
        inline int LWrist=13, RWrist=16, LHip=1, RHip=4;
        inline int LKnee=2, RKnee=5, LAnkle=3, RAnkle=17;
    }
}
