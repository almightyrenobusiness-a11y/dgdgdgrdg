#pragma once
#include "Memory.h"
#include "Offsets.h"
#include "Vector.h"
#include <string>

struct Bone { Vec3 pos; };

class Entity {
public:
    uintptr_t address = 0;
    uintptr_t pawn    = 0;
    int       team      = 0;
    int       health    = 0;
    int       maxHealth = 100;
    bool      dormant   = false;
    Vec3      position{};
    std::string opName;
    Bone      bones[20]{};

    bool Read(uintptr_t entAddr) {
        address = entAddr;
        pawn = Memory::Read<uintptr_t>(address + Offsets::Entity::Pawn);
        if (!pawn) return false;
        dormant   = Memory::Read<bool>(pawn + Offsets::Entity::IsDormant);
        team      = Memory::Read<int>(pawn + Offsets::Entity::TeamID);
        health    = Memory::Read<int>(pawn + Offsets::Entity::Health);
        maxHealth = Memory::Read<int>(pawn + Offsets::Entity::MaxHealth);
        position  = Memory::Read<Vec3>(pawn + Offsets::Entity::Position);
        opName    = Memory::ReadString(pawn + Offsets::Entity::OperatorName, 32);

        uintptr_t boneArr = Memory::Read<uintptr_t>(pawn + Offsets::Entity::BoneArray);
        if (boneArr) {
            for (int i = 0; i < 20; ++i)
                bones[i].pos = Memory::Read<Vec3>(boneArr + i * 0x30 + 0x10);
        }
        return true;
    }

    bool Alive() const { return health > 0 && !dormant; }
    bool Enemy(int localTeam) const { return team != localTeam; }
};
