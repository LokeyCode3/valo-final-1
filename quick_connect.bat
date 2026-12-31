@echo off
REM Valorant Stealth - Quick Start Connection Test
REM Starts daemon and tests connection

echo ==================================================
echo  Valorant Stealth - Quick Start Test
echo ==================================================
echo.

REM Start daemon in background
echo [*] Starting daemon...
start /b "daemon" cmd /c "cd /d %~dp0win_daemon\build && start ValorantDaemon.exe"
timeout /t 2 /nobreak >nul

REM Check if daemon started
netstat -an | findstr ":5000" | findstr "LISTENING" >nul
if %errorlevel% neq 0 (
    echo [-] Daemon failed to start
    echo Please start ValorantDaemon.exe manually
    pause
    exit /b 1
)

echo [+] Daemon started and listening on port 5000
echo.

REM Run connection test
echo [*] Testing connection...
echo.
python test_connection.py

echo.
echo ==================================================
echo  Test completed
echo ==================================================
echo.

REM Clean up: stop daemon
echo [*] Stopping daemon...
taskkill /F /IM ValorantDaemon.exe >nul 2>&1

pause
