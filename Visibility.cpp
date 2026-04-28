#include "Visibility.h"
#include "Memory.h"
#include "Offsets.h"

// Add this offset to your Offsets.h -- placeholder default here.
// VisibleFlag: bool inside the pawn, toggled when ray from local cam hits
// no occluder before reaching target's chest.
namespace Offsets { namespace Entity { inline uintptr_t VisibleFlag = 0x06A0; } }

namespace vis {

bool IsVisible(const Entity& e, int /*boneIdx*/) {
    if (!e.pawn) return false;
    return Memory::Read<bool>(e.pawn + Offsets::Entity::VisibleFlag);
}

} // namespace vis
