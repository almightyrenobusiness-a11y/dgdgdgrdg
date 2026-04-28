// Shared between driver and client.
// Random IOCTL codes per build -- swap these in your CI for polymorphism.
#pragma once

#include <windows.h>
#include <winioctl.h>
#define INFERNO_DEVICE_NAME  L"\\Device\\inx_4f2a"
#define INFERNO_SYMLINK_NAME L"\\DosDevices\\inx_4f2a"
#define INFERNO_USER_PATH    L"\\\\.\\inx_4f2a"

// Use a non-Microsoft device type to avoid colliding with named filters.
#define INFERNO_DEVICE_TYPE  0x8123

#define IOCTL_INX_PING   CTL_CODE(INFERNO_DEVICE_TYPE, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_INX_ATTACH CTL_CODE(INFERNO_DEVICE_TYPE, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_INX_READ   CTL_CODE(INFERNO_DEVICE_TYPE, 0x803, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_INX_WRITE  CTL_CODE(INFERNO_DEVICE_TYPE, 0x804, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_INX_BASE   CTL_CODE(INFERNO_DEVICE_TYPE, 0x805, METHOD_BUFFERED, FILE_ANY_ACCESS)

#pragma pack(push, 1)
typedef struct _INX_ATTACH_REQ {
    unsigned long pid;
} INX_ATTACH_REQ;

typedef struct _INX_RW_REQ {
    unsigned long long address;
    unsigned long      size;
    // For writes, payload follows this struct in the input buffer.
    // For reads, the response is written into the output buffer.
} INX_RW_REQ;

typedef struct _INX_BASE_REQ {
    wchar_t module[64];
} INX_BASE_REQ;

typedef struct _INX_BASE_RESP {
    unsigned long long base;
    unsigned long long size;
} INX_BASE_RESP;
#pragma pack(pop)

#define INX_MAX_RW 0x4000  // 16 KB per call
