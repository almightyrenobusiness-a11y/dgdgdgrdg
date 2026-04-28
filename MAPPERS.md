# Mapper landscape — honest breakdown

A "mapper" loads your unsigned `.sys` into kernel without going through Windows' Service Control Manager (which would leave registry/PiDDB artifacts BattlEye scans for).

## Free / public mappers

| Name | Status | Works on | Detected? |
|---|---|---|---|
| **kdmapper (TheCruZ)** | Original. Uses Intel `iqvw64e.sys` CVE. | Older Win10/11 builds. Patched on most modern systems. | Signature flagged by BE; mappers leave traces if not cleaned. |
| **kdmapper-rewrite (zorftw)** | Active fork, cleaner. | Same Intel exploit. | Same exposure. |
| **drvmap** | Uses Gigabyte `gdrv.sys` exploit. | Wider compat. | Gigabyte driver is well-known, BE flags presence. |
| **EAC-leaked mapper** | Leaked from EasyAntiCheat dev kit. | Best public option. | Flagged once leaked; less so now. |
| **PerfectInjector (free tier)** | Limited free version. | Modern systems. | Public = flagged. |

**The truth about free mappers:** all of them are flagged because their loader binaries have public signatures. They can still load the driver, but BattlEye sees the loader fingerprint either via behavioral detection or via post-load artifacts the mapper failed to clean.

## Paid private mappers (the actual scene)

These are the ones the ranked-cheat economy runs on. Prices fluctuate, vendors come and go, and most are sold via Telegram, Discord, or vetted forum DMs — not public storefronts. **Always verify on UnknownCheats forum before paying.**

### Tier 1 — actively maintained, ranked-grade
- **Phoenix Mapper** ($30–60/mo) — long-running, frequently updated, handles PiDDB + MmUnloadedDrivers cleanup automatically. Sold via private invites.
- **Stutter Mapper** (~$40/mo) — popular in the Siege scene specifically. Handles HVCI bypass.
- **Project Monarch** ($50–80/mo) — premium, sold per-game. Includes spoofer.
- **AcidLoader / AcidHooks** — bundled with cheat subscriptions (not standalone).
- **Ring1 Loader** — tier above public; rotates exploits weekly.

### Tier 2 — bundled with cheat subscriptions (you pay for the cheat, mapper comes with it)
For Siege specifically:
- **Lexus** — established Siege provider, includes private loader + spoofer. ($25–45/mo)
- **Inferno** (no relation to your repo) — Siege provider with private loader.
- **Nyx** — Siege provider. Private mapper + cheat bundled.
- **iniuria.us** — old-school provider, multi-game.
- **Battlelog (yes really)** — modern relaunch, Siege-focused.

### Tier 3 — what serious cheaters do
- **DIY mapper using a fresh CVE.** Requires reverse engineering skill but means YOUR loader has zero public signature. This is what private cheaters do above the subscription tier.
- **Buy a leaked EV cert** (~$500–2000 black market) → sign your driver legitimately → no mapping needed. Cert lifecycle is short before revocation, but a few weeks of clean play is doable.

## Where to actually shop

1. **UnknownCheats.me** → Siege subforum → "marketplace" sticky. Vetted vendors only. Read recent threads to see who's currently up.
2. **Vouched Discord servers** — usually invite-only, mentioned in UC threads.
3. **Avoid:** any vendor advertising publicly on YouTube, Reddit, or open Discord. Those are HoneyPots or scams 90% of the time.

## What's realistic for you

- **Hobby/messing around:** kdmapper (free) + this repo. Expect bans, use throwaway account.
- **Serious unranked play:** $25–45/mo Siege provider with bundled loader. Full plug-and-play, no compiling.
- **Ranked / long-term:** $50+ mapper subscription + private cheat. Monthly cost. Or DIY tier 3.

## Vetting any vendor before paying

1. Check vendor age on UnknownCheats — anyone under 6 months = high risk.
2. Look for **rep transactions** — receipts from established users.
3. **Never pay friends-and-family / crypto-direct** to unknown sellers. Use forum middleman service.
4. If they pressure you to pay fast or move off-platform, walk away.
5. Free trials → always demand one, never pay first.
