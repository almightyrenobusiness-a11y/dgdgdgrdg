@echo off
setlocal EnableDelayedExpansion
title InfernoZ - Load and Launch

echo.
echo ============================================================
echo   InfernoZ loader
echo   1. Manual-maps the .sys via kdmapper
echo   2. Launches the cheat .exe
echo ============================================================
echo.

:: Must be admin (kdmapper needs SeLoadDriverPrivilege)
net session >nul 2>&1
if errorlevel 1 (
    echo [X] Not admin. Right-click load.bat -^> "Run as administrator"
    pause & exit /b 1
)

:: Find the .sys (polymorph might rename later, but stays *.sys)
set SYSFILE=
for %%f in (*.sys) do set SYSFILE=%%f
if "!SYSFILE!"=="" (
    echo [X] No .sys found in this folder. Build it via build.bat first.
    pause & exit /b 1
)
echo [+] Driver: !SYSFILE!

:: Find the .exe (skip Dumper.exe and kdmapper)
set EXEFILE=
for %%f in (*.exe) do (
    if /I not "%%f"=="Dumper.exe" if /I not "%%f"=="kdmapper.exe" set EXEFILE=%%f
)
if "!EXEFILE!"=="" (
    echo [X] No cheat .exe found. Build first.
    pause & exit /b 1
)
echo [+] Cheat:  !EXEFILE!

:: ---- kdmapper check (built by ONE_CLICK_INSTALL) ----
if not exist kdmapper.exe (
    echo [X] kdmapper.exe missing. Run ONE_CLICK_INSTALL.bat again -- it builds kdmapper from source.
    echo     If install said "kdmapper.exe not produced", scroll up in that window for msbuild errors.
    pause & exit /b 1
)

:: ---- Pre-flight check: is Siege running? ----
tasklist /FI "IMAGENAME eq RainbowSix.exe" 2>nul | find /I "RainbowSix.exe" >nul
if errorlevel 1 (
    echo [!] Rainbow Six Siege is NOT running. Launch the game and sit at the main menu.
    echo     Press any key once Siege is at the menu...
    pause >nul
)

:: ---- Map driver ----
echo.
echo [*] Manual-mapping !SYSFILE! ...
kdmapper.exe !SYSFILE!
if errorlevel 1 (
    echo.
    echo [X] kdmapper failed. Possible reasons:
    echo     1. Your Windows is fully patched - Intel iqvw64e exploit closed.
    echo        Solution: use a newer mapper ^(drvmap, paid mapper - see MAPPERS.md^)
    echo     2. Antivirus blocked it. Add exclusions for kdmapper.exe AND !SYSFILE!.
    echo     3. Hyper-V / VBS / HVCI is enabled. Disable in BIOS+Windows Security.
    pause & exit /b 1
)

echo [+] Driver mapped.

:: ---- Launch cheat ----
timeout /t 2 /nobreak >nul
echo [*] Launching !EXEFILE! ...
start "" "!EXEFILE!"

echo.
echo ============================================================
echo  Cheat is running. Press INSERT in-game to open the menu.
echo  Tab back to Siege and queue up.
echo ============================================================
echo.
echo  This window can be closed.
pause
