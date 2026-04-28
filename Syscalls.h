// Direct syscall layer.
//
// Walks ntdll's export table, finds the Nt* stub, parses its SSN
// (System Service Number) from the prologue, and exposes a clean
// `syscall` instruction trampoline. Bypasses user-mode hooks placed
// on ntdll by anti-cheat / EDR / sandboxes.
//
// Only used for the highest-risk APIs we genuinely need:
//   NtCreateFile          (driver handle open)
//   NtDeviceIoControlFile (every driver IOCTL)
//   NtClose               (handle close)
//
// Everything else can stay on dyn-API hashed resolution.

#pragma once
#include <Windows.h>
#include <winternl.h>
#include <cstdint>

namespace sc {

bool Init();

// Direct-syscall wrappers (signatures match the Nt* originals).
NTSTATUS NtCreateFile_Direct(
    PHANDLE FileHandle, ACCESS_MASK DesiredAccess,
    POBJECT_ATTRIBUTES ObjectAttributes, PIO_STATUS_BLOCK IoStatusBlock,
    PLARGE_INTEGER AllocationSize, ULONG FileAttributes, ULONG ShareAccess,
    ULONG CreateDisposition, ULONG CreateOptions,
    PVOID EaBuffer, ULONG EaLength);

NTSTATUS NtDeviceIoControlFile_Direct(
    HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext,
    PIO_STATUS_BLOCK IoStatusBlock, ULONG IoControlCode,
    PVOID InputBuffer, ULONG InputBufferLength,
    PVOID OutputBuffer, ULONG OutputBufferLength);

NTSTATUS NtClose_Direct(HANDLE Handle);

} // namespace sc
