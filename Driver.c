/*
 *  InfernoX kernel driver
 *  ----------------------
 *  Minimal IOCTL handler exposing arbitrary read / write / module-base lookup
 *  against an attached target process via MmCopyVirtualMemory.
 *
 *  Designed to be loaded via a manual mapper (kdmapper / drvmap / EAC-leak).
 *  Do NOT install as a service -- that leaves traces in the registry,
 *  PnP database, and PiDDBCacheTable.
 */

#include <ntifs.h>
#include <ntddk.h>
#include "../shared/Ioctl.h"

NTKERNELAPI NTSTATUS NTAPI MmCopyVirtualMemory(
    PEPROCESS  SourceProcess,
    PVOID      SourceAddress,
    PEPROCESS  TargetProcess,
    PVOID      TargetAddress,
    SIZE_T     BufferSize,
    KPROCESSOR_MODE PreviousMode,
    PSIZE_T    ReturnSize);

typedef struct _LDR_DATA_TABLE_ENTRY_FULL {
    LIST_ENTRY     InLoadOrderLinks;
    LIST_ENTRY     InMemoryOrderLinks;
    LIST_ENTRY     InInitOrderLinks;
    PVOID          DllBase;
    PVOID          EntryPoint;
    ULONG          SizeOfImage;
    UNICODE_STRING FullDllName;
    UNICODE_STRING BaseDllName;
} LDR_DATA_TABLE_ENTRY_FULL, *PLDR_DATA_TABLE_ENTRY_FULL;

typedef struct _PEB_LDR_DATA_FULL {
    ULONG      Length;
    BOOLEAN    Initialized;
    PVOID      SsHandle;
    LIST_ENTRY InLoadOrderModuleList;
} PEB_LDR_DATA_FULL, *PPEB_LDR_DATA_FULL;

typedef struct _PEB_FULL {
    UCHAR              Reserved1[2];
    UCHAR              BeingDebugged;
    UCHAR              Reserved2[1];
    PVOID              Reserved3[2];
    PPEB_LDR_DATA_FULL Ldr;
} PEB_FULL, *PPEB_FULL;

NTKERNELAPI PPEB_FULL NTAPI PsGetProcessPeb(PEPROCESS Process);

static HANDLE g_targetPid = NULL;

static NTSTATUS RwTargetMemory(ULONG_PTR address, PVOID local, SIZE_T size, BOOLEAN write)
{
    PEPROCESS  target = NULL;
    NTSTATUS   st = PsLookupProcessByProcessId(g_targetPid, &target);
    if (!NT_SUCCESS(st)) return st;

    SIZE_T done = 0;
    if (write) {
        st = MmCopyVirtualMemory(PsGetCurrentProcess(), local,
                                 target, (PVOID)address,
                                 size, KernelMode, &done);
    } else {
        st = MmCopyVirtualMemory(target, (PVOID)address,
                                 PsGetCurrentProcess(), local,
                                 size, KernelMode, &done);
    }
    ObDereferenceObject(target);
    return st;
}

static NTSTATUS ResolveModuleBase(PCWSTR name, PULONG_PTR outBase, PULONG outSize)
{
    PEPROCESS target = NULL;
    NTSTATUS  st = PsLookupProcessByProcessId(g_targetPid, &target);
    if (!NT_SUCCESS(st)) return st;

    KAPC_STATE apc;
    KeStackAttachProcess(target, &apc);

    PPEB_FULL peb = PsGetProcessPeb(target);
    if (!peb || !peb->Ldr) {
        KeUnstackDetachProcess(&apc);
        ObDereferenceObject(target);
        return STATUS_UNSUCCESSFUL;
    }

    UNICODE_STRING want;
    RtlInitUnicodeString(&want, name);

    NTSTATUS final = STATUS_NOT_FOUND;
    for (PLIST_ENTRY e = peb->Ldr->InLoadOrderModuleList.Flink;
         e != &peb->Ldr->InLoadOrderModuleList;
         e = e->Flink)
    {
        PLDR_DATA_TABLE_ENTRY_FULL m = CONTAINING_RECORD(e, LDR_DATA_TABLE_ENTRY_FULL, InLoadOrderLinks);
        if (m->BaseDllName.Buffer && RtlEqualUnicodeString(&m->BaseDllName, &want, TRUE)) {
            *outBase = (ULONG_PTR)m->DllBase;
            *outSize = m->SizeOfImage;
            final = STATUS_SUCCESS;
            break;
        }
    }

    KeUnstackDetachProcess(&apc);
    ObDereferenceObject(target);
    return final;
}

static NTSTATUS DispatchIoctl(PDEVICE_OBJECT dev, PIRP irp)
{
    UNREFERENCED_PARAMETER(dev);
    PIO_STACK_LOCATION sp = IoGetCurrentIrpStackLocation(irp);
    ULONG  inLen  = sp->Parameters.DeviceIoControl.InputBufferLength;
    ULONG  outLen = sp->Parameters.DeviceIoControl.OutputBufferLength;
    ULONG  code   = sp->Parameters.DeviceIoControl.IoControlCode;
    PVOID  buf    = irp->AssociatedIrp.SystemBuffer;

    NTSTATUS st = STATUS_INVALID_DEVICE_REQUEST;
    ULONG_PTR info = 0;

    switch (code) {
    case IOCTL_INX_PING:
        st = STATUS_SUCCESS;
        break;

    case IOCTL_INX_ATTACH:
        if (inLen >= sizeof(INX_ATTACH_REQ)) {
            INX_ATTACH_REQ* r = (INX_ATTACH_REQ*)buf;
            g_targetPid = (HANDLE)(ULONG_PTR)r->pid;
            st = STATUS_SUCCESS;
        } else {
            st = STATUS_BUFFER_TOO_SMALL;
        }
        break;

    case IOCTL_INX_READ:
        if (inLen >= sizeof(INX_RW_REQ) && g_targetPid) {
            INX_RW_REQ* r = (INX_RW_REQ*)buf;
            if (r->size > INX_MAX_RW || outLen < r->size) { st = STATUS_BUFFER_TOO_SMALL; break; }
            st = RwTargetMemory((ULONG_PTR)r->address, buf, r->size, FALSE);
            if (NT_SUCCESS(st)) info = r->size;
        }
        break;

    case IOCTL_INX_WRITE:
        if (inLen >= sizeof(INX_RW_REQ) + 1 && g_targetPid) {
            INX_RW_REQ* r = (INX_RW_REQ*)buf;
            if (r->size > INX_MAX_RW || inLen < sizeof(INX_RW_REQ) + r->size) { st = STATUS_BUFFER_TOO_SMALL; break; }
            PVOID payload = (PUCHAR)buf + sizeof(INX_RW_REQ);
            st = RwTargetMemory((ULONG_PTR)r->address, payload, r->size, TRUE);
        }
        break;

    case IOCTL_INX_BASE:
        if (inLen >= sizeof(INX_BASE_REQ) && outLen >= sizeof(INX_BASE_RESP) && g_targetPid) {
            INX_BASE_REQ*  q = (INX_BASE_REQ*)buf;
            INX_BASE_RESP  resp = { 0, 0 };
            q->module[63] = 0;
            st = ResolveModuleBase(q->module, (PULONG_PTR)&resp.base, (PULONG)&resp.size);
            if (NT_SUCCESS(st)) {
                RtlCopyMemory(buf, &resp, sizeof(resp));
                info = sizeof(resp);
            }
        }
        break;
    }

    irp->IoStatus.Status      = st;
    irp->IoStatus.Information = info;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return st;
}

static NTSTATUS DispatchCreateClose(PDEVICE_OBJECT dev, PIRP irp)
{
    UNREFERENCED_PARAMETER(dev);
    irp->IoStatus.Status      = STATUS_SUCCESS;
    irp->IoStatus.Information = 0;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

VOID DriverUnload(PDRIVER_OBJECT drv)
{
    UNICODE_STRING sym;
    RtlInitUnicodeString(&sym, INFERNO_SYMLINK_NAME);
    IoDeleteSymbolicLink(&sym);
    if (drv->DeviceObject) IoDeleteDevice(drv->DeviceObject);
}

NTSTATUS DriverEntry(PDRIVER_OBJECT drv, PUNICODE_STRING reg)
{
    UNREFERENCED_PARAMETER(reg);

    UNICODE_STRING devName, symName;
    RtlInitUnicodeString(&devName, INFERNO_DEVICE_NAME);
    RtlInitUnicodeString(&symName, INFERNO_SYMLINK_NAME);

    PDEVICE_OBJECT devObj = NULL;
    NTSTATUS st = IoCreateDevice(drv, 0, &devName, FILE_DEVICE_UNKNOWN,
                                 FILE_DEVICE_SECURE_OPEN, FALSE, &devObj);
    if (!NT_SUCCESS(st)) return st;

    st = IoCreateSymbolicLink(&symName, &devName);
    if (!NT_SUCCESS(st)) { IoDeleteDevice(devObj); return st; }

    drv->MajorFunction[IRP_MJ_CREATE]         = DispatchCreateClose;
    drv->MajorFunction[IRP_MJ_CLOSE]          = DispatchCreateClose;
    drv->MajorFunction[IRP_MJ_DEVICE_CONTROL] = DispatchIoctl;
    drv->DriverUnload = DriverUnload;

    devObj->Flags |= DO_BUFFERED_IO;
    devObj->Flags &= ~DO_DEVICE_INITIALIZING;

    // ===== SELF-CLEAN =====
    // 1. Zero our PE headers in kernel memory so a memory scan can't match
    //    the on-disk image. We keep code section intact (we still execute).
    // 2. Detach the DriverObject's DriverSection from PsLoadedModuleList so
    //    we don't appear in `EnumDeviceDrivers` or `ZwQuerySystemInformation`.
    {
        PVOID image = drv->DriverStart;
        if (image) {
            // Header page (first 0x1000 bytes) is read-only mapped; remap RW first.
            PMDL mdl = IoAllocateMdl(image, 0x1000, FALSE, FALSE, NULL);
            if (mdl) {
                MmBuildMdlForNonPagedPool(mdl);
                PVOID rw = MmMapLockedPagesSpecifyCache(
                    mdl, KernelMode, MmCached, NULL, FALSE, NormalPagePriority);
                if (rw) {
                    RtlZeroMemory(rw, 0x1000);
                    MmUnmapLockedPages(rw, mdl);
                }
                IoFreeMdl(mdl);
            }
        }

        // Detach from PsLoadedModuleList -- the DriverSection field of
        // DriverObject points to a LDR_DATA_TABLE_ENTRY in the chain.
        PLIST_ENTRY entry = (PLIST_ENTRY)drv->DriverSection;
        if (entry && entry->Flink && entry->Blink) {
            entry->Blink->Flink = entry->Flink;
            entry->Flink->Blink = entry->Blink;
            // Self-loop so any walker that finds us via DriverObject->DriverSection
            // sees a single isolated entry rather than a deletion artifact.
            entry->Flink = entry->Blink = entry;
        }
    }

    return STATUS_SUCCESS;
}
