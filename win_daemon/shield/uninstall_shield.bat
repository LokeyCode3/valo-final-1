@echo off
REM ---------------------------------------------------------------------------
REM Uninstall the Shield Mode kernel driver.
REM Must be run from an Administrator command prompt.
REM ---------------------------------------------------------------------------

setlocal

set "DRIVER_NAME=ValorantShield"

echo [*] Stopping %DRIVER_NAME%...
sc stop %DRIVER_NAME% >nul 2>&1

echo [*] Deleting %DRIVER_NAME%...
sc delete %DRIVER_NAME%
if errorlevel 1 (
  echo [!] Failed to delete service.
  exit /b 1
)

echo.
echo [OK] %DRIVER_NAME% removed.
echo.

endlocal