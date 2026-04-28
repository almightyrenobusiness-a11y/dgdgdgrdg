# InfernoX -- Stealth Notes

Detailed breakdown of every detection vector closed in this build, what each
mitigation actually does, and what's still open.

## 1. Memory access -- driver only

**Vector:** Anti-cheats hook `NtOpenProcess` / `NtReadVirtualMemory` and
flag any handle to the protected game process with `VM_READ` rights.

**Mitigation:** All read/write goes through the kernel driver via
`MmCopyVirtualMemory`. The user-mode client never opens a handle to the game
at all. `Memory::Read<T>()` is a templated wrapper around an IOCTL.

**Still open:**
-  AC could scan kernel memory for unknown drivers. Manual mapping helps but
   a kernel-mode integrity scanner can still find the loaded image. Mitigate
   by zeroing PE headers post-`DriverEntry` and remapping the .text section
   to anonymous pages.

## 2. Driver loading -- manual map only

**Vector:** `CreateService` / `NtLoadDriver` writes registry entries and
populates `PiDDBCacheTable` and `MmUnloadedDrivers`. Anti-cheats walk both.

**Mitigation:** Use `kdmapper` (or equivalent). Clean the loader's traces
post-load -- a good mapper does this automatically. The driver does not call
`IoCreateDriver`, doesn't register a service, doesn't appear in
`fltmc instances` output.

**Still open:**
-  Mapper exploits get patched. Keep multiple mapper options ready.
-  EAC's user-mode service can still scan `\Driver\*` namespace for unknown
   driver objects -- name your device with random characters per build.

## 3. Overlay window -- excluded from capture

**Vector:** BattlEye periodically takes screenshots of the game window and
sends them home for visual cheat detection. OBS, Discord screen-share, and
the Windows Snipping Tool also capture top-level windows.

**Mitigation:** `SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE)`.
The window is invisible to the entire DXGI/desktop-capture pipeline -- BE
gets a clean shot of the game with no overlay.

**Still open:**
-  `WDA_EXCLUDEFROMCAPTURE` is itself a flagable setting. Some ACs check
   `GetWindowDisplayAffinity` on every top-level window and treat the flag
   as suspicious. To beat this, render the overlay inside another process
   (NVIDIA shared surface, Discord overlay process, etc.) -- bigger lift.

## 4. Window enumeration

**Vector:** `EnumWindows` from a kernel callback or user-mode scanner.

**Mitigation:** `WS_EX_TOOLWINDOW` (no taskbar, no Alt-Tab),
`WS_EX_NOREDIRECTIONBITMAP` (no DWM redirection surface), random class name
and title each run, `io.IniFilename = nullptr` so no `imgui.ini` artifact
appears next to the executable.

**Still open:**
-  An AC that walks `EnumWindows` + checks `GetWindowDisplayAffinity` will
   still see the window even if the class is randomized. See note #3.

## 5. Static analysis -- strings

**Vector:** `strings.exe` / IDA / Ghidra dump readable strings. Plaintext
"RainbowSix.exe", "Inferno", "ESP enabled", etc. is an instant fingerprint.

**Mitigation:** `OBF()` and `OBFW()` macros XOR-encrypt at compile time.
Strings live as XOR'd `unsigned char` arrays in `.rdata` and decrypt to a
thread-local buffer on use. Use them for: target process name, driver
symlink, internal feature labels.

**Still open:**
-  ImGui menu labels ("ESP", "Aimbot") are still plaintext because they go
   straight into the ImGui draw list. Either patch ImGui to take XOR strings
   or live with it -- ImGui menu labels alone aren't enough to flag a build.
-  Single XOR is trivial to break statically. Use a per-string random key
   for higher difficulty.

## 6. Static analysis -- imports

**Vector:** `dumpbin /imports svchost_aux.exe` reveals every API the binary
calls. `OpenProcess` + `ReadProcessMemory` + `SetWindowDisplayAffinity` is a
near-perfect cheat fingerprint.

**Mitigation:** `dynapi::Init()` walks `kernel32.dll` and `user32.dll`
export tables, hashes export names with FNV-1a, and resolves the functions
we need by hash. The binary's IAT contains only generic things
(`GetSystemMetrics`, `RegisterClassExW`, etc.). `OpenProcess` is gone
entirely -- we don't use it.

**Still open:**
-  Anti-cheats don't only look at the IAT, they hook the actual function
   addresses too. Dyn-API doesn't bypass that -- the call still goes through
   `kernel32!CreateFileW`. Mitigation for that level is direct syscalls
   (`syscall` instruction with the SSN looked up from ntdll), or rendering
   the overlay in a process that's already trusted.

## 7. Binary fingerprinting

**Vector:** Anti-cheats hash the .text section of running processes and
match against known cheat fingerprints.

**Mitigation:** Per-build polymorphism via:
-  Different IOCTL codes (edit `shared/Ioctl.h` per release)
-  Different driver/device names
-  Different output binary name (`OUTPUT_NAME` in CMake)
-  Compiler flags `/GL /LTCG /OPT:ICF /MERGE:.rdata=.text` collapse the
   layout differently each build

**Still open:**
-  This is mitigation, not bypass. A determined AC will still notice
   structural similarities. A real production pipeline pipes the build
   through LLVM obfuscator-ng for control-flow flattening, instruction
   substitution, and string splitting.

## 8. HWID lock

**Vector:** A leaked binary lets researchers reverse it on a clean VM and
publish detection signatures.

**Mitigation:** `hwid::Compute()` SHA-256s the SMBIOS firmware table.
`hwid::IsAllowed()` checks the result against a hardcoded allowlist that
your loader populates per customer. Wrong machine -> immediate exit.

**Still open:**
-  An attacker can patch out the HWID check. Strengthen by making memory
   offsets / pointer chains depend on the HWID hash so a patched binary
   produces garbage values, not a working cheat.

## 9. Behavioral fingerprints (the unfixable category)

**Vector:** Even with everything above, AC servers do statistical analysis:
-  Aimbot: instant snap to head, perfect tracking through smoke/walls,
   non-human reaction times.
-  Wallhack: pre-aiming corners with no audio cue, tracking enemies through
   walls without line of sight.

**Mitigation (out of scope for this template):**
-  Humanizer curves on the aim path (Bezier with jitter, overshoot, settle).
-  Random reaction-time delay between target acquired and movement start
   (80-160ms drawn from a normal distribution).
-  Don't fire through walls. Don't aim through walls. Don't track when not
   visually exposed.
-  Cap pixel-per-tick mouse delta to a humanly-plausible value.

These are rage-vs-legit-tier decisions. If you want a legit-tier aimbot
behavior layer, ask and I'll bolt it onto `Aimbot.cpp`.

## What I cannot promise

Anti-cheat is an arms race. The mitigations above represent the public
state of the art for the **architecture layer** of an external cheat. They
will not protect against:

-  Zero-day kernel anti-cheat exploits patched after this template is written
-  Manual review by an AC analyst who has your binary
-  Server-side telemetry that flags impossibly accurate gameplay
-  Hardware bans from a kernel-level signature on your motherboard

Use a clean Windows install, a separate gaming account, and a HWID spoofer
(out of scope here) if you actually care about not eating a perma.
