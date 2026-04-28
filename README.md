# InfernoX Driver

Minimal kernel driver. Build with the WDK (10.0.22621 or newer) targeting Windows 10/11 x64.

## Build via Visual Studio + WDK

1. Install the Windows Driver Kit + SDK and the "Spectre-mitigated libs" component.
2. Create an "Empty WDM Driver" project named `InfernoXDrv`.
3. Add `Driver.c` and the `shared/Ioctl.h` header to the project.
4. Set platform to **x64**, configuration to **Release**.
5. Build. Output: `InfernoXDrv.sys`.

## Build via EWDK command line (alternative)

```bat
LaunchBuildEnv.cmd
cl /nologo /W3 /O2 /Zi /D_AMD64_ /D_WIN64 /DNDEBUG ^
   /I"%WDKContentRoot%\Include\%Version_Number%\km" ^
   /I"%WDKContentRoot%\Include\%Version_Number%\km\crt" ^
   /I"%WDKContentRoot%\Include\%Version_Number%\shared" ^
   /c Driver.c
link /nologo /SUBSYSTEM:NATIVE,10.00 /DRIVER /ENTRY:DriverEntry /MACHINE:X64 ^
     /LIBPATH:"%WDKContentRoot%\Lib\%Version_Number%\km\x64" ^
     ntoskrnl.lib hal.lib /OUT:InfernoXDrv.sys Driver.obj
```

## Loading -- DO NOT install as a service

Never use `sc create` / `CreateService` to load this. That writes to:
- `HKLM\SYSTEM\CurrentControlSet\Services\<name>` (registry artifact)
- `PiDDBCacheTable` (kernel-tracked unloaded driver list)
- `MmUnloadedDrivers` (kernel-tracked unloaded driver names)

All three are scanned by anti-cheat. Use a **manual mapper** instead:

| Mapper | Notes |
|---|---|
| **kdmapper** | Uses Intel iqvw64e.sys vulnerability. Patched on most modern systems but still works on older builds. |
| **drvmap** | Uses gdrv.sys (Gigabyte). |
| **EAC-leaked mapper** | Cleanest; depends on which exploit chain you have access to. |

The mapper loads the .sys image into kernel memory, calls `DriverEntry` directly, and never registers it with PnP or the SCM. The driver leaves no on-disk service trace.

## Cleanup post-load

After mapping, the mapper itself should:
- Wipe the loader's footprints from `PiDDBCacheTable`
- Clear the entry from `MmUnloadedDrivers` (which is the loader, not your driver, but still an artifact)
- Zero the original .sys headers in kernel memory

A good mapper handles this for you. Verify with a tool like `PiDDBCacheTable-cleaner` after load.

## Driver -> client communication

The client opens `\\.\inx_4f2a` and sends IOCTLs (see `shared/Ioctl.h`):
- `IOCTL_INX_ATTACH`  -- bind to a target PID
- `IOCTL_INX_READ`    -- read N bytes from target VA
- `IOCTL_INX_WRITE`   -- write N bytes to target VA
- `IOCTL_INX_BASE`    -- resolve a module base inside the target

Per-build polymorphism: change the `INFERNO_DEVICE_NAME`, `INFERNO_DEVICE_TYPE`, and IOCTL function codes in `shared/Ioctl.h` for every release. Keep the driver and client in sync.
