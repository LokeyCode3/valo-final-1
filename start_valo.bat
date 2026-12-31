@echo off
cls
title Valorant Stealth App - Auto Launcher

echo ============================================
echo    Valorant Stealth Application
echo ============================================
echo.
echo This will automatically:
echo   1. Start the daemon (server)
echo   2. Open the PowerShell client
echo   3. Display connection status
echo.

REM Start daemon if not running
netstat -an 2>nul | findstr ":5000 LISTENING" >nul
if %errorlevel% neq 0 (
    echo [*] Starting Valorant Daemon...
    cd win_daemon
    build_daemon.bat >nul 2>&1
    if exist build\svchost.exe (
        start "" "build\svchost.exe"
        timeout /t 3 /nobreak >nul
    )
    cd /d "%~dp0"
) else (
    echo [+] Daemon is already running
)

REM Setup PowerShell
powershell -Command "Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass" >nul 2>&1

REM Show daemon status
echo [*] Daemon Status: %errorlevel%
netstat -an | findstr ":5000"

echo.
echo ============================================
echo   Testing Connection...
echo ============================================

REM Run quick test client
powershell -ExecutionPolicy Bypass -File "win_client\client_ps.ps1"

echo.
echo ============================================
echo   Application Test Complete!
echo ============================================
echo.
echo To run again, just double-click this file.
echo.
pause
