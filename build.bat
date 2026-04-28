@echo off
setlocal EnableDelayedExpansion
title InfernoZ - Build

:: PATH safety - ensure System32 + tool dirs are reachable
set "PATH=%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\WindowsPowerShell\v1.0;%PATH%"
set "PATH=%PATH%;%ProgramFiles%\Git\cmd;%ProgramFiles%\CMake\bin"
set "PATH=%PATH%;%LocalAppData%\Programs\Python\Python312;%ProgramFiles%\Python312"

echo.
echo ============================================================
echo  InfernoZ build  ^(hardened + polymorphic^)
echo ============================================================
echo.

:: ---- Sanity check tools ----
where git   >nul 2>nul || ( echo [X] git missing.   Run ONE_CLICK_INSTALL.bat first. & pause & exit /b 1 )
where cmake >nul 2>nul || ( echo [X] cmake missing. Run ONE_CLICK_INSTALL.bat first. & pause & exit /b 1 )

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "!VSWHERE!" ( echo [X] VS 2022 missing. Run ONE_CLICK_INSTALL.bat first. & pause & exit /b 1 )
for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VSPATH=%%i
if "!VSPATH!"=="" ( echo [X] VS C++ workload missing. & pause & exit /b 1 )

:: ---- 1. Polymorph pass (regenerates randomized values) ----
where python >nul 2>nul
if errorlevel 1 (
    echo [!] Python missing — skipping polymorph randomization. Build will use defaults.
) else (
    echo [*] Running Polymorph.py ^(per-build randomization^) ...
    python Polymorph.py
)

:: ---- 2. Fetch ImGui ----
if not exist third_party\imgui\imgui.cpp (
    echo [*] Cloning ImGui ...
    if not exist third_party mkdir third_party
    git clone --depth 1 https://github.com/ocornut/imgui third_party\imgui
    if errorlevel 1 ( echo [X] ImGui clone failed. & pause & exit /b 1 )
)

:: ---- 3. CMake configure ----
if not exist build mkdir build
echo [*] CMake configure ...
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || ( echo [X] CMake configure failed. & pause & exit /b 1 )

:: ---- 4. Compile ----
echo [*] Compiling ^(2-4 minutes^) ...
cmake --build build --config Release --parallel || ( echo [X] Build failed. & pause & exit /b 1 )

:: ---- 5. Driver build (if WDK available) ----
set WDK_OK=0
if exist "%ProgramFiles(x86)%\Windows Kits\10\Include\" (
    for /d %%v in ("%ProgramFiles(x86)%\Windows Kits\10\Include\*") do (
        if exist "%%v\km\ntddk.h" set WDK_OK=1
    )
)
if !WDK_OK!==1 (
    if exist driver_proj\InfernoXDrv.vcxproj (
        echo [*] Building InfernoXDrv.sys ...
        call "!VSPATH!\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
        msbuild driver_proj\InfernoXDrv.vcxproj /p:Configuration=Release /p:Platform=x64 /nologo /v:m
    )
) else (
    echo [!] WDK not found — .sys driver not built. Cheat will run but driver-dependent features off.
)

:: ---- 6. Stage outputs ----
if not exist dist mkdir dist
copy /Y build\Release\*.exe              dist\          >nul 2>nul
copy /Y driver_proj\x64\Release\*.sys    dist\          >nul 2>nul
copy /Y load.bat                         dist\          >nul 2>nul

:: ---- 7. Strip metadata + randomize PE timestamp ----
where powershell >nul 2>nul
if not errorlevel 1 (
    powershell -NoProfile -Command ^
        "Get-ChildItem dist\*.exe | ForEach-Object { (Get-Item $_).LastWriteTime = (Get-Date).AddDays(-(Get-Random -Min 30 -Max 800)) }"
)

echo.
echo ============================================================
echo  BUILD DONE
echo ============================================================
dir /B dist
echo.
echo  Next: cd dist  ^&  double-click load.bat
echo.
pause
