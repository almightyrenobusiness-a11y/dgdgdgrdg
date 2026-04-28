// Spectator / killcam / death gating.
//
// Three suppression triggers, any of which silences aimbot + dim ESP visuals:
//   1. Enemy currently spectating any teammate  -> they will see your aim path
//   2. Recent-kill grace period (default 3s)    -> killcam viewer sees your last 3s
//   3. Local player dead                        -> spectated by killer / replay
//
// Read the local pawn's spectator list once per frame in OnFrameUpdate().
// Detect kills by polling the local player's kill counter.

#pragma once

namespace spec {

void OnFrameUpdate();           // call once per Tick()
bool ShouldSuppress();          // aimbot consults this, returns instantly
bool InKillcamGrace();
bool LocalDead();
int  EnemySpectatorCount();
void NotifyKillEvent(int newCount);   // called automatically by OnFrameUpdate

} // namespace spec
