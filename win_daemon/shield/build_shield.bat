@echo off
REM ---------------------------------------------------------------------------
REM Valorant Stealth Cheat - Shield Mode kernel driver build script
REM
REM Requires: Windows Driver Kit (WDK) + Visual Studio Build Tools.
REM Run from a "x64 Native Tools Command Prompt for VS".
REM
REM Output: build\shield.sys
REM ---------------------------------------------------------------------------

setlocal

echo ============================================
echo  Building Shield Mode kernel driver
echo ============================================

if not exist build mkdir build

REM --- Locate the WDK -------------------------------------------------------
if "%WDKContentRoot%"=="" (
  echo [!] WDK_CONTENT_ROOT not set. Attempting default path...
  set "WDKContentRoot=C:\Program Files (x86)\Windows Kits\10"
)

REM --- Compiler flags -------------------------------------------------------
set "KDIR=/I %WDKContentRoot%\Include\km /I %WDKContentRoot%\Include\shared /I %WDKContentRoot%\Include\cppwinrt"
set "CFLAGS=/kernel /D_AMD64_ /D_WIN32_WINNT=0x0A00 /O2 /W3 /Fo build\\"

REM --- Compile the driver ---------------------------------------------------
echo [1/2] Compiling shield.c ...
cl %CFLAGS% %KDIR% /c shield\shield.c /Fe:build\shield.obj

if errorlevel 1 (
  echo [!] Compilation failed.
  exit /b 1
)

REM --- Link into a .sys -----------------------------------------------------
echo [2/2] Linking shield.sys ...
link /SUBSYSTEM:NATIVE /DRIVER /ENTRY:DriverEntry ^
     /MACHINE:X64 ^
     build\shield.obj ^
     /OUT:build\shield.sys ^
     kernel32.lib

if errorlevel 1 (
  echo [!] Link failed.
  exit /b 1
)

echo.
echo [OK] build\shield.sys created.
echo.
echo To install (as Administrator):
echo   sc create ValorantShield type= kernel binPath= "%CD%\build\shield.sys"
echo   sc start ValorantShield
echo.
echo To verify:
echo   build\ValorantDaemon.exe --shield-selftest
echo.

endlocal