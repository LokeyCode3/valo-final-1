@echo off
REM ---------------------------------------------------------------------------
REM Install the Shield Mode kernel driver.
REM Must be run from an Administrator command prompt.
REM ---------------------------------------------------------------------------

setlocal

set "DRIVER_NAME=ValorantShield"
set "SYS_PATH=%CD%\build\shield.sys"

if not exist "%SYS_PATH%" (
  echo [!] build\shield.sys not found. Run build_shield.bat first.
  exit /b 1
)

echo [*] Stopping existing service (if any)...
sc stop %DRIVER_NAME% >nul 2>&1

echo [*] Deleting existing service (if any)...
sc delete %DRIVER_NAME% >nul 2>&1

echo [*] Creating service...
sc create %DRIVER_NAME% type= kernel start= demand binPath= "%SYS_PATH%"
if errorlevel 1 (
  echo [!] Failed to create service.
  exit /b 1
)

echo [*] Starting service...
sc start %DRIVER_NAME%
if errorlevel 1 (
  echo [!] Failed to start service. Check Event Viewer for details.
  exit /b 1
)

echo.
echo [OK] %DRIVER_NAME% installed and started.
echo     Device path: \\.\ValorantShield
echo.

endlocal