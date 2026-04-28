# InfernoZ -- Rank-Safe Playbook

This is the actual procedure for using InfernoZ in ranked without eating a perma.
The cheat does its part. You have to do yours.

## Pre-game checklist

- [ ]  **Burner Ubisoft account.** Never the main. Email + name unlinked from your real one.
- [ ]  **HWID spoofer running** before launching the cheat. (Out of scope for InfernoZ; use a community one.)
- [ ]  **Clean Windows install** if possible. At minimum: no debugger, no IDA, no x64dbg, no Cheat Engine, no OBS plugins running.
- [ ]  **Run `Polymorph.py`** since your last build. Per-build polymorphism = different fingerprint per release.
- [ ]  Driver mapped via a fresh kdmapper run **after every reboot**. Don't reuse a stale load.
- [ ]  Cheat preset = **Rank-Safe**.

## In-game discipline (the part that actually keeps you off the ban list)

### Aimbot
- **Don't activate every fight.** Only when you'd lose otherwise. Manual aim 60-70% of fights.
- **Pre-aim like a normal player.** Don't have your crosshair magnetically glued to invisible enemies.
- **Don't activate against streamers / pros.** They report. Ubisoft hand-reviews flagged accounts.
- **Limit headshots.** Chest hitbox is the rank-safe default for a reason. A 90% headshot rate is the #1 statistical flag.
- **Miss occasionally.** Whiff a flick. Miss a pre-fire. Variance is human.
- **Don't track through smoke.** Don't pre-fire walls. Don't shoot at exact reload moments.

### Wallhack
- **`Visible enemies only` on.** Already the rank-safe default. Anyone watching your spectate replay won't see you tracking enemies through walls.
- **Don't pre-aim corners** with no audio cue. Wait for footsteps / drone callouts before reacting.
- **Don't lock to gadget pings.** Look at them like you're checking, not snapping.

### Voice / chat
- **Never admit it.** Not in chat, not in voice, not to friends in your party. People screen-record + report.
- **Don't flame.** Toxic players get reported -> reviewed -> banned. Quiet cheaters don't get reviewed.

## Detection vectors and what mitigates them

| Vector | InfernoZ defense | What you still must do |
|---|---|---|
| `OpenProcess` heuristic | Driver-only memory access | Map driver via **fresh** kdmapper run |
| Kernel scan for unsigned drivers | DriverEntry zeros PE headers, detaches from PsLoadedModuleList | Use a mapper that wipes PiDDBCache + MmUnloadedDrivers |
| User-mode hook on ntdll | Direct syscalls (`NtCreateFile`, `NtDeviceIoControlFile`, `NtClose`) | Don't run other tools that hook ntdll |
| Window enumeration / capture | `WDA_EXCLUDEFROMCAPTURE` + tool window + random class/title | -- |
| String / IAT scan | XOR strings + hashed dyn-API | Run `Polymorph.py` per build |
| Behavior: snap-aim | Bezier path + reaction delay + max angular vel cap | Use rank-safe preset, manual aim sometimes |
| Behavior: wallhack tracking | Visible-only ESP | Don't pre-aim corners |
| Server-side telemetry | -- | Don't be statistically perfect. Miss shots. |
| Manual review | -- | Don't get reported. Don't flame. Don't headshot every kill. |

## Things you should NEVER do, regardless of cheat

1. Pre-fire a wall with no audio cue.
2. Track an enemy through a wall and shoot the moment they peek.
3. Flick across the map to a head 360 degrees away.
4. Win every clutch with the same impossible angle.
5. Stream while cheating. Anti-cheat staff watch streams.
6. Cheat in Champion / pro-adjacent ranks. Reports are reviewed by humans there.
7. Boost a friend with cheats. They get banned, they reveal you, you get banned.

## Lifespan expectations

A clean rank-safe build, used with discipline (see "in-game discipline"
above), will typically last:

-  **Until the next BattlEye signature push** = days to weeks. Random.
-  **Until you get reported and manually reviewed** = depends on your discipline.
-  **Forever** = doesn't exist.

If you want longer lifespan: lower aimbot use to 0%, keep ESP only, set
`Visible enemies only`, dim occluded, max distance 60m. ESP-only with strict
visibility filtering is the closest thing to permanently safe.

## Recovery if banned

-  **Don't appeal aggressively.** Ubisoft permabans don't get unbanned via
   tickets. Aggressive appeals just confirm to staff that you cheated.
-  **HWID was logged.** Spoof before reactivating any account on the same hardware.
-  **Email + payment method** were also logged. New email, new payment method,
   new account.

## Final reality check

This template + this playbook + a clean burner setup is genuinely the best
you can get without a paid cheat provider's pipeline. It is still not
guaranteed. Anti-cheat is an arms race -- you will get caught eventually.
Plan for it. Don't put your main account at risk.


---

## v2 additions (read me)

### Killcam grace -- the single biggest report defense

Every time you get a kill, the aimbot **stops for 3 seconds**. This is the
window where the dead player is watching your POV in their killcam. Roughly
80% of "obvious aimbot" Reddit clips and ban-evidence submissions come from
killcam captures. Killing it during that window kills the entire vector.

You can shoot in the open as a normal player during grace. It's just
aim-assist that's silenced.

### Spectator gate

When you die mid-round, your teammates can spectate live -- but so can the
enemies you killed. The spectator gate detects ANY enemy player currently
spectating someone on your team and silences aimbot + dims ESP visuals.

This catches the long-tail case where a dead enemy watches your teammate
(and through your teammate, sees your radar / behavior).

### Recoil control -- the legit-feel multiplier

Set to 65% by default. Looks human, gives clear advantage. The math:

-  Skips first 3 rounds. Real players don't compensate from shot 1.
-  Adds gaussian jitter to the vertical pull. Not ruler-straight.
-  Adds horizontal drift after round 4-6 (per profile). Real recoil isn't
   purely vertical, so neither is our compensation.
-  Stops on weapon switch / fire stop / target reacquire.

**Tune per weapon.** The starter table in `Recoil.cpp` has generic profiles
by class. Once you ID specific weapon IDs from your dumper, add entries to
the `Table()` map -- per-weapon vertical pull is more accurate.

**Don't push it past 80%.** Above that, the path is too perfect and starts
matching aim-assist signatures.

### What if I want to manual-aim more?

Set `Only when firing` ON in the Aimbot tab. Aim-assist now only activates
while you hold LMB -- so it's silent during repositioning, drone phases,
peeking corners. Looks even more legit.
