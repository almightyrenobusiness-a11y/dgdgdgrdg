# InfernoZ — True One-Click Setup

## ⚠️ Reality check first

**This is a public-source cheat. It is NOT ranked-safe.** BattlEye + MouseTrap fingerprint public binaries within hours. Even with all the hardening I've added (per-build polymorphism, randomized device names + IOCTL codes, stripped PDBs, merged sections, XOR-encoded strings), a savvy AC team will catch it. **Use a throwaway account.** Don't put this on your main.

For real ranked play, see `MAPPERS.md` — paid private cheats + private mappers cost $25–80/month and exist for a reason.

## How to install (3 steps)

### 1. Extract this zip somewhere
e.g. `C:\InfernoZ\` — that's now your build folder.

### 2. Right-click `ONE_CLICK_INSTALL.bat` → "Run as administrator"
It does ALL of this automatically:
- Installs Git, CMake, Visual Studio Build Tools (if missing) via winget
- Clones the InfernoZ source
- Copies the patch files in
- Auto-edits `main.cpp` to add the SigScan hook
- Runs Polymorph.py (per-build randomization)
- Compiles `.exe` + `.sys` (if WDK installed)
- Stages everything in `dist\`

Total time: **~15 minutes** (most of it is downloading Visual Studio).

### 3. Add Defender exclusion + run `load.bat`
The installer already built kdmapper from source and dropped it in `dist\` for you. Just:
1. Add a Defender exclusion for the `dist\` folder (Settings → Virus & threat protection → Exclusions). AV will eat the .sys otherwise.
2. Launch Siege → main menu
3. Right-click `dist\load.bat` → "Run as administrator"

`load.bat` will:
- Verify Siege is running
- Map the .sys via kdmapper
- Launch the cheat .exe
- Press **Insert** in-game for the menu

That's it.

## Hardening included

| Feature | What it does |
|---|---|
| **Per-build polymorphism** | Every compile randomizes: output exe name, kernel device name, IOCTL function codes, XOR string key. No two builds have the same signature. |
| **PDB stripping** | `/DEBUG:NONE` — no symbol leaks identifying your build. |
| **Section merging** | `.rdata` and `.pdata` merged into `.text`, less data to fingerprint. |
| **No buffer cookies** | `/GS-` — no `__security_cookie` artifact. |
| **No RTTI** | `/GR-` — no leaked class names. |
| **Random PE timestamp** | post-build PowerShell randomizes file LastWriteTime. |
| **XOR-encoded strings** | "RainbowSix.exe", "BEService.exe" etc. encoded per-build. |
| **Dynamic offset resolution** | SigScan finds offsets via byte patterns at runtime — no static address fingerprint. |
| **Plausible exe names** | `audiosrv_helper`, `wlansvc_diag`, etc. — picked randomly per build. |

## After every Siege patch

1. Launch Siege, sit at main menu
2. `cd dist`
3. `Dumper.exe` — refreshes offsets, writes `Offsets_dumped.h`
4. If sigscan is still working you don't need to do anything else
5. If a pattern broke after patch, edit `SigScan.cpp` → fix the broken `g_patterns[]` entry → rebuild

## Files in this patch

```
ONE_CLICK_INSTALL.bat   ← run this once
build.bat               ← rebuild whenever you want a fresh polymorphic binary
load.bat                ← run before each gaming session (admin)
Polymorph.py            ← randomizer (called by build.bat)
CMakeLists.txt          ← hardened build config
Offsets.h               ← runtime-populated offsets
SigScan.h / .cpp        ← pattern scanner
Dumper/                 ← standalone offset dumper
driver_proj/            ← VS kernel driver project
MAPPERS.md              ← paid private mapper landscape
README_FIRST.md         ← this file
```
