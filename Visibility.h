// Visibility check via game-side line-of-sight.
//
// Reads the engine's "visible" flag if the offset is known, otherwise
// approximates by raycasting from local eye to target bone using engine
// world geometry. The fallback uses bone-trace cached every Tick().
//
// In Siege, the engine maintains a per-pawn visibility bitfield updated
// each game tick. We read it directly when possible -- fastest + most
// accurate.

#pragma once
#include "Entity.h"

namespace vis {

bool IsVisible(const Entity& e, int boneIdx);

} // namespace vis
