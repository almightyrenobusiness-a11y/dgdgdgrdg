@echo off
setlocal EnableDelayedExpansion
title InfernoZ - One-Click Install (v5)

:: ============================================================
:: Force System32 + tool dirs onto PATH so everything works
:: regardless of the user's current PATH state.
:: ============================================================
set "PATH=%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\WindowsPowerShell\v1.0;%SystemRoot%\System32\Wbem;%PATH%"
set "PATH=%PATH%;%ProgramFiles%\Git\cmd;%ProgramFiles%\CMake\bin"
set "PATH=%PATH%;%ProgramFiles%\Python312;%ProgramFiles%\Python312\Scripts"
set "PATH=%PATH%;%LocalAppData%\Programs\Python\Python312;%LocalAppData%\Programs\Python\Python312\Scripts"

set "PWSH=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
set "ROBOCOPY=%SystemRoot%\System32\robocopy.exe"

echo.
echo ============================================================
echo   InfernoZ ONE-CLICK INSTALLER  ^(v5^)
echo ============================================================
echo.

if not exist "%PWSH%" ( echo [X] PowerShell missing - corrupted Windows. & pause & exit /b 1 )

net session >nul 2>&1
if errorlevel 1 ( echo [X] Not admin. Right-click -^> "Run as administrator" & pause & exit /b 1 )

where winget >nul 2>nul || ( echo [X] winget missing - install "App Installer" from Microsoft Store. & pause & exit /b 1 )
echo [+] Admin + winget OK
echo.

:: ---- Tools (will skip if already installed) ----
echo [*] Ensuring Git, CMake, Python, VS Build Tools are installed...
winget install -e --id Git.Git --silent --accept-source-agreements --accept-package-agreements 2>nul
winget install -e --id Kitware.CMake --silent --accept-source-agreements --accept-package-agreements 2>nul
winget install -e --id Python.Python.3.12 --silent --accept-source-agreements --accept-package-agreements 2>nul
winget install -e --id Microsoft.VisualStudio.2022.BuildTools --silent --override "--quiet --wait --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.Windows11SDK.22621 --includeRecommended" --accept-source-agreements --accept-package-agreements 2>nul

:: Re-add common install dirs in case install just dropped them somewhere new
for %%P in (
    "%ProgramFiles%\Git\cmd"
    "%ProgramFiles(x86)%\Git\cmd"
    "%ProgramFiles%\CMake\bin"
    "%LocalAppData%\Programs\Python\Python312"
    "%LocalAppData%\Programs\Python\Python312\Scripts"
) do (
    if exist "%%~P" set "PATH=!PATH!;%%~P"
)

where git >nul 2>nul || ( echo [X] git not on PATH. Reboot and try again. & pause & exit /b 1 )
where cmake >nul 2>nul || ( echo [X] cmake not on PATH. Reboot and try again. & pause & exit /b 1 )

:: Locate VS
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "!VSWHERE!" ( echo [X] vswhere missing. Reboot and try again. & pause & exit /b 1 )
for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if "!VSPATH!"=="" ( echo [X] VS C++ workload not found. Reboot and try again. & pause & exit /b 1 )
echo [+] VS path: !VSPATH!
call "!VSPATH!\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul

:: Re-force System32 after VsDevCmd
set "PATH=%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\WindowsPowerShell\v1.0;!PATH!"

:: ---- Clone main repo ----
set "REPO_DIR=%~dp0infernoz"
if not exist "!REPO_DIR!\main.cpp" (
    echo [*] Cloning InfernoZ source ...
    git clone https://github.com/almightyrenobusiness-a11y/infernoz "!REPO_DIR!" || ( echo [X] Clone failed. & pause & exit /b 1 )
) else (
    echo [+] Repo already cloned.
)

:: ---- Apply patch files ----
echo [*] Copying patch files into repo ...
copy /Y "%~dp0CMakeLists.txt"   "!REPO_DIR!\" >nul
copy /Y "%~dp0Offsets.h"        "!REPO_DIR!\" >nul
copy /Y "%~dp0SigScan.h"        "!REPO_DIR!\" >nul
copy /Y "%~dp0SigScan.cpp"      "!REPO_DIR!\" >nul
copy /Y "%~dp0build.bat"        "!REPO_DIR!\" >nul
copy /Y "%~dp0load.bat"         "!REPO_DIR!\" >nul
copy /Y "%~dp0Polymorph.py"     "!REPO_DIR!\" >nul
"%ROBOCOPY%" "%~dp0Dumper"      "!REPO_DIR!\Dumper"      /E /NJH /NJS /NDL /NFL /NC /NS >nul
"%ROBOCOPY%" "%~dp0driver_proj" "!REPO_DIR!\driver_proj" /E /NJH /NJS /NDL /NFL /NC /NS >nul

:: ---- Patch sources via dedicated PowerShell script ----
echo [*] Patching source files...
"%PWSH%" -NoProfile -ExecutionPolicy Bypass -File "%~dp0patch_sources.ps1" -RepoDir "!REPO_DIR!"

:: ---- Build cheat ----
echo.
echo [*] Building cheat ...
pushd "!REPO_DIR!"
call build.bat
set BUILD_RC=!errorlevel!
popd

if !BUILD_RC! NEQ 0 (
    echo.
    echo [X] Cheat build failed. Scroll up for errors.
    echo     Common fixes:
    echo       - reboot and re-run if 1st run after VS install
    echo       - paste the first compile error to me to patch
    pause & exit /b 1
)

:: ---- Build kdmapper ----
echo.
echo ============================================================
echo  Building kdmapper from source ^(TheCruZ/kdmapper^)
echo ============================================================
set "KDMAP_DIR=%~dp0kdmapper_src"
if not exist "!KDMAP_DIR!\kdmapper" (
    echo [*] Cloning kdmapper ...
    git clone https://github.com/TheCruZ/kdmapper "!KDMAP_DIR!" || ( echo [!] kdmapper clone failed - skipping. & goto :done )
) else (
    echo [+] kdmapper source already present.
)

pushd "!KDMAP_DIR!"
echo [*] Compiling kdmapper Release x64 ...
msbuild kdmapper.sln /p:Configuration=Release /p:Platform=x64 /nologo /v:m
if errorlevel 1 (
    if exist kdmapper\kdmapper.vcxproj (
        msbuild kdmapper\kdmapper.vcxproj /p:Configuration=Release /p:Platform=x64 /nologo /v:m
    )
)
popd

:: Find any kdmapper*.exe (TheCruZ output is kdmapper_Release.exe)
set "FOUND_KDMAP="
pushd "!KDMAP_DIR!"
for /r %%f in (kdmapper*.exe) do (
    if not defined FOUND_KDMAP set "FOUND_KDMAP=%%~ff"
)
popd
if "!FOUND_KDMAP!"=="" (
    echo [!] kdmapper.exe not produced. You can grab a precompiled one from
    echo     UnknownCheats forum and drop it in dist\
) else (
    echo [+] Found kdmapper at: !FOUND_KDMAP!
    if not exist "!REPO_DIR!\dist" mkdir "!REPO_DIR!\dist"
    copy /Y "!FOUND_KDMAP!" "!REPO_DIR!\dist\kdmapper.exe" >nul
    if exist "!REPO_DIR!\dist\kdmapper.exe" (
        echo [+] Copied to !REPO_DIR!\dist\kdmapper.exe
    ) else (
        echo [!] Copy failed - check that path manually.
    )
)

:done
echo.
echo ============================================================
echo  ALL DONE
echo  Outputs:  !REPO_DIR!\dist\
echo  Run:      right-click !REPO_DIR!\dist\load.bat -^> Run as administrator
echo ============================================================
echo.
echo Files in dist\:
if exist "!REPO_DIR!\dist" dir /B "!REPO_DIR!\dist"
echo.
pause
