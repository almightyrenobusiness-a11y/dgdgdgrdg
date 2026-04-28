// Dynamic API resolution -- avoids leaving suspicious imports in the IAT.
//
// At init: walk the loaded ntdll/kernel32/user32 export tables and pull the
// addresses we need by hashed name. No "OpenProcess", "ReadProcessMemory",
// "CreateFileW", etc. show up in `dumpbin /imports`.
#pragma once
#include <Windows.h>

namespace dynapi {

bool Init();

// Resolved function pointers
extern decltype(&CreateFileW)            pCreateFileW;
extern decltype(&DeviceIoControl)        pDeviceIoControl;
extern decltype(&CloseHandle)            pCloseHandle;
extern decltype(&GetWindowLongW)         pGetWindowLongW;
extern decltype(&SetWindowLongW)         pSetWindowLongW;
extern decltype(&SetWindowDisplayAffinity) pSetDisplayAffinity;

} // namespace dynapi
