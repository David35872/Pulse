@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not "%~1"=="" if /i not "%~1"=="signed" exit /b 2
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (echo Use the x64 Native Tools Command Prompt for VS 2022. & exit /b 1)
where cl.exe >nul || exit /b 1
where rc.exe >nul || exit /b 1
if not exist dist mkdir dist
if not exist build mkdir build
set "CL="
set "_CL_="
set "LINK="
set "_LINK_="
set "opts=/nologo /std:c17 /utf-8 /O2 /MT /W3 /GS /sdl /guard:cf /Gy /Gw /D_CRT_SECURE_NO_WARNINGS"
set "libs=kernel32.lib user32.lib advapi32.lib shell32.lib gdi32.lib dwmapi.lib powrprof.lib ole32.lib bcrypt.lib"
set "flags=/MACHINE:X64 /STACK:8388608,131072 /DYNAMICBASE /HIGHENTROPYVA /NXCOMPAT /GUARD:CF /CETCOMPAT /MANIFEST:NO /INCREMENTAL:NO /OPT:REF,ICF /DEBUG:NONE"
set "ps=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
cl /nologo /std:c17 /utf-8 /MT /GS tests\policy.c /Fobuild\policy.obj /Febuild\policy.exe || exit /b 1
build\policy.exe || exit /b 1
cl %opts% tests\automation.c /Fobuild\automation.obj /Febuild\automation.exe kernel32.lib || exit /b 1
build\automation.exe || exit /b 1
cl %opts% tests\frames.c /Fobuild\frames.obj /Febuild\frames.exe kernel32.lib || exit /b 1
build\frames.exe || exit /b 1
"%ps%" -NoProfile -NonInteractive -Command "if ((Get-FileHash -LiteralPath 'assets\PresentMon-2.6.1-x64.exe' -Algorithm SHA256 -ErrorAction Stop).Hash -ne '809c339627136cb618b1c702a330045614d90bed42a9a4c74f0d817d8142845a') {throw 'Unexpected PresentMon binary'}" || exit /b 1
rc /nologo /fo build\app.res assets\app.rc || exit /b 1
cl %opts% src\main.c /Fobuild\main.obj /Fedist\Pulse.exe build\app.res %libs% /link /SUBSYSTEM:WINDOWS %flags% || exit /b 1
if /i "%~1"=="signed" (
 "%ps%" -NoProfile -File tools\sign.ps1 Pulse.exe || exit /b 1
)
rc /nologo /d SETUP /fo build\setup.res assets\app.rc || exit /b 1
cl %opts% src\setup.c /Fobuild\setup.obj /Fedist\PulseSetup.exe build\setup.res %libs% /link /SUBSYSTEM:WINDOWS %flags% || exit /b 1
rc /nologo /d CHECK /fo build\check.res assets\app.rc || exit /b 1
cl %opts% tests\integration.c /Fobuild\integration.obj /Fedist\PulseCheck.exe build\check.res %libs% /link /SUBSYSTEM:CONSOLE %flags% || exit /b 1
if /i "%~1"=="signed" (
 "%ps%" -NoProfile -File tools\sign.ps1 PulseSetup.exe || exit /b 1
 "%ps%" -NoProfile -File tools\sign.ps1 PulseCheck.exe || exit /b 1
)
copy /Y dist\Pulse.exe Pulse.exe >nul || exit /b 1
set "mode=unsigned"
if /i "%~1"=="signed" set "mode=signed"
"%ps%" -NoProfile -File tools\package.ps1 "%mode%" || exit /b 1
echo Build complete.
