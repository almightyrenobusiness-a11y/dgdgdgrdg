// Humanizer -- the single biggest defense against statistical / behavior bans.
//
// Replaces the old "snap to target" aim with:
//   1. Reaction delay (gaussian, ~120ms +/- 35ms) before any movement starts
//   2. Bezier-curved mouse path (overshoot + settle, like a real hand)
//   3. Max angular velocity cap (no instant 180s)
//   4. Per-target lock cooldown (can't switch instantly between heads)
//   5. No movement when target not yet visible (visibility-gated)
//
// The math: we sample a cubic Bezier from cursor to target, with two control
// points jittered orthogonal to the line by a humanly-realistic amount.
// We then move the mouse along the curve over N frames at a capped speed.

#pragma once
#include <chrono>
#include "Vector.h"

namespace humanizer {

void  Reset();
void  Begin(Vec2 from, Vec2 to);   // call when target acquired / changed
bool  Active();
Vec2  Step(float frameDelta);      // returns absolute screen pos to move toward
bool  ReactionElapsed();           // returns true after gaussian delay completes
void  NotifyVisibilityLost();      // forces release / cooldown

float CurrentMaxStepPx();          // angular cap converted to pixels for this frame
} // namespace humanizer
