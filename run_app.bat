@echo off
title Valorant Stealth - Complete Runner
echo ========================================
echo   Valorant Stealth Application Runner
echo ========================================
echo.

REM Check if already running
echo [*] Checking if daemon is already running...
netstat -an 2>nul | findstr ":5000 LISTENING" >nul
if %errorlevel% equ 0 (
    echo [+] Daemon is already running on port 5000
) else (
    echo [*] Starting daemon...
    cd win_daemon
    if exist build_daemon.bat (
        build_daemon.bat
    )
    if exist build\svchost.exe (
        start "" "build\svchost.exe"
        timeout /t 2 /nobreak >nul
        echo [+] Daemon started!
    ) else (
        echo [-] Daemon build not found
        pause
        exit /b 1
    )
)
cd /d "%~dp0"

REM Set PowerShell execution policy for this session
echo [*] Configuring PowerShell...
powershell -Command "Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass" >nul 2>&1

echo.
echo ========================================
echo   Please Choose:
echo ========================================
echo [1] Quick Test Client (PowerShell)
echo [2] Full Console Client (C Application)
echo [3] Just Run Daemon (Server Only)
echo [4] Exit
echo.
set /p choice=Enter your choice (1-4):

if "%choice%"=="1" (
    echo.
    echo [*] Running Quick Test Client...
    start "" "win_client\client_ps.ps1"
    pause
)

if "%choice%"=="2" (
    echo.
    echo [*] Building Full Client...
    cd win_client
    if exist gcc.exe (
        gcc -Wall -O2 -o simple_client.exe simple_client.c -lws2_32 -lbcrypt
        if %errorlevel% equ 0 (
            echo [+] Client built successfully!
            echo.
            set /p run_now=Run client now? (Y/N):
            if /i "%run_now%"=="Y" (
                start "" "simple_client.exe"
            )
        ) else (
            echo [-] Build failed (MinGW/gcc not found)
            echo    Install MinGW from: https://mingw-w64.org/
        )
    ) else (
        echo [-] gcc not found in PATH
        echo    Install MinGW or MSYS2 from: https://mingw-w64.org/
    )
    cd /d "%~dp0"
    pause
)

if "%choice%"=="3" (
    echo.
    echo [*] Daemon is running in background
    echo [*] You can close this window
    echo [*] Press any key to check status...
    pause
    netstat -an | findstr ":5000"
)

if "%choice%"=="4" (
    echo.
    echo Exiting...
    taskkill /F /FI "WINDOWTITLE eq Valorant Stealth*" >nul 2>&1
    exit /b 0
)

echo.
echo Invalid choice! Exiting...
pause
exit /b 1
