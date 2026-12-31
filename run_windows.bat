@echo off
echo ============================================
echo Valorant Stealth Cheat - Windows Launcher
echo ============================================
echo.

REM Check if running from Desktop
if exist "run_windows.bat" (
    echo Running from current location...
) else (
    echo Running from project root...
)

REM Build if needed
if not exist "win_daemon\build\ValorantDaemon.exe" (
    echo Building Windows Daemon...
    cd win_daemon
    make build
    cd ..
)

echo.
echo ============================================
echo Starting Valorant Stealth Daemon...
echo ============================================
echo.

REM Launch daemon with absolute path
start "" "win_daemon\build\ValorantDaemon.exe"

echo.
echo ============================================
echo Daemon launched successfully!
echo ============================================
echo.
echo NEXT STEPS:
echo   1. Open Valorant (VALORANT.exe)
echo   2. Press Home or Pos1 key in-game
echo   3. Cheat overlay will appear
echo.
echo If overlay doesn't show:
echo   - Make sure Valorant is running
echo   - Press Home/Pos1 key while in-game
echo   - Check task manager for daemon process
echo.
echo ============================================
echo.
pause
