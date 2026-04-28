// Recoil compensation with humanizer.
//
// While LMB held + alive + has weapon:
//   - Detect each shot via firing flag transitions (or ammo decrement)
//   - Look up per-weapon profile (vertical pull, horizontal drift)
//   - Apply compensating mouse delta with gaussian jitter
//   - Skip first N rounds so we don't perfectly compensate from shot 1
//     (real players don't, that's the #1 fingerprint)
//   - Stop on weapon switch / target change / fire stop

#pragma once
#include <cstdint>

namespace recoil {

void Tick();
void OnWeaponSwitch();

struct Profile {
    float verticalPxPerShot;
    int   horizDriftStartShot;     // shot N onward we add horizontal drift
    float horizDriftMag;           // pixels per shot, gaussian magnitude
    float intervalMs;              // expected ms between shots (rate of fire)
};

const Profile& ProfileFor(uint32_t weaponId);

} // namespace recoil
