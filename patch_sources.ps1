# patch_sources.ps1 (v6)
# Fixes the compile bugs in the InfernoZ source.

param(
    [Parameter(Mandatory=$true)]
    [string]$RepoDir
)

# ---- Fix 1: Memory.cpp '../../shared/Ioctl.h' -> 'Ioctl.h' ----
$memPath = Join-Path $RepoDir "Memory.cpp"
if (Test-Path $memPath) {
    $c = Get-Content $memPath -Raw
    if ($c -match '\.\./\.\./shared/Ioctl\.h') {
        $c = $c -replace '\.\./\.\./shared/Ioctl\.h', 'Ioctl.h'
        Set-Content $memPath -Value $c -Encoding UTF8 -NoNewline
        Write-Host "    [+] Memory.cpp Ioctl.h path fixed"
    } else {
        Write-Host "    [+] Memory.cpp Ioctl path already OK"
    }
}

# ---- Fix 2: Ioctl.h needs <winioctl.h> for CTL_CODE / METHOD_BUFFERED / FILE_ANY_ACCESS ----
$ioctlPath = Join-Path $RepoDir "Ioctl.h"
if (Test-Path $ioctlPath) {
    $c = Get-Content $ioctlPath -Raw
    if ($c -notmatch '#include\s*<winioctl\.h>') {
        # Inject after #pragma once if present, else at top
        if ($c -match '#pragma\s+once') {
            $c = $c -replace '(#pragma\s+once\s*\r?\n)', "`$1#include <windows.h>`r`n#include <winioctl.h>`r`n"
        } else {
            $c = "#include <windows.h>`r`n#include <winioctl.h>`r`n" + $c
        }
        Set-Content $ioctlPath -Value $c -Encoding UTF8 -NoNewline
        Write-Host "    [+] Ioctl.h winioctl.h include added"
    } else {
        Write-Host "    [+] Ioctl.h winioctl include already OK"
    }
}

# ---- Fix 3: Syscalls.cpp - add <initializer_list> ----
$sysPath = Join-Path $RepoDir "Syscalls.cpp"
if (Test-Path $sysPath) {
    $c = Get-Content $sysPath -Raw
    if ($c -notmatch '#include\s*<initializer_list>') {
        if ($c -match '#include\s*<[^>]+>\s*\r?\n') {
            $c = [regex]::Replace($c, '(#include\s*<[^>]+>\s*\r?\n)', "`$1#include <initializer_list>`r`n", 1)
        } else {
            $c = "#include <initializer_list>`r`n" + $c
        }
        Set-Content $sysPath -Value $c -Encoding UTF8 -NoNewline
        Write-Host "    [+] Syscalls.cpp initializer_list include added"
    } else {
        Write-Host "    [+] Syscalls.cpp initializer_list already OK"
    }

    # ---- Fix 4: Function pointer casts through void* ----
    # MSVC won't C-cast uint8_t[16] -> function pointer directly.
    $c = Get-Content $sysPath -Raw
    $count = 0
    # Match patterns like ((Fn)g_stubCreateFile)
    $newC = [regex]::Replace($c, '\(\(Fn\)(g_stub\w+)\)', {
        param($m)
        $script:count++
        "((Fn)(void*)$($m.Groups[1].Value))"
    })
    if ($count -gt 0) {
        Set-Content $sysPath -Value $newC -Encoding UTF8 -NoNewline
        Write-Host "    [+] Syscalls.cpp function pointer casts fixed ($count sites)"
    } else {
        Write-Host "    [+] Syscalls.cpp casts already OK"
    }
}

# ---- Fix 5: main.cpp - inject SigScan call ----
$mainPath = Join-Path $RepoDir "main.cpp"
if (Test-Path $mainPath) {
    $c = Get-Content $mainPath -Raw
    if ($c -notmatch 'SigScan::ResolveAll') {
        if ($c -notmatch '#include\s*"SigScan\.h"') {
            $c = "#include `"SigScan.h`"`r`n" + $c
        }
        $pattern = '(Memory::ResolveBase\([^;]+;)'
        $replacement = "`$1`r`n    if (!SigScan::ResolveAll()) { OutputDebugStringA(SigScan::LastError().c_str()); }"
        $newC = [regex]::Replace($c, $pattern, $replacement, 'Singleline')
        if ($newC -ne $c) {
            Set-Content $mainPath -Value $newC -Encoding UTF8 -NoNewline
            Write-Host "    [+] main.cpp SigScan call inserted"
        } else {
            $pattern2 = '(int\s+(?:WINAPI\s+)?wWinMain\s*\([^)]*\)\s*\{)'
            $newC = [regex]::Replace($c, $pattern2, "`$1`r`n    SigScan::ResolveAll();", 'Singleline')
            if ($newC -ne $c) {
                Set-Content $mainPath -Value $newC -Encoding UTF8 -NoNewline
                Write-Host "    [+] main.cpp SigScan call inserted (WinMain fallback)"
            } else {
                Write-Host "    [!] main.cpp - couldn't auto-inject. Patch with main_patch.txt manually."
            }
        }
    } else {
        Write-Host "    [+] main.cpp already patched"
    }
}

Write-Host "`n[+] Source patching complete."
