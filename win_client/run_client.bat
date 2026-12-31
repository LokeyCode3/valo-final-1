@echo off
echo ========================================
echo   Valorant Simple Client
echo ========================================
echo.

REM Check if gcc is available
where gcc >nul 2>&1
if %errorlevel% neq 0 (
    echo ERROR: MinGW (gcc) not found!
    echo Install MinGW-w64 from: https://mingw-w64.org/
    pause
    exit /b 1
)

REM Check if daemon is running
echo [*] Checking if ValorantDaemon.exe is running...
tasklist | findstr "svchost.exe" >nul
if %errorlevel% equ 0 (
    echo [+] Daemon appears to be running
) else (
    echo [-] Daemon not running. Starting daemon...
    start "" "build_daemon.bat"
)

echo.
echo [*] Building client...
gcc -Wall -O2 -o simple_client.exe simple_client.c -lws2_32 -lbcrypt

if %errorlevel% equ 0 (
    echo.
    echo [+] Build successful!
    echo.
    echo Instructions:
    echo 1. Make sure ValorantDaemon.exe is running
    echo 2. Run simple_client.exe
    echo 3. Client will connect to daemon on port 5000
    echo.
    echo [1] Run client now
    echo [2] Exit
    echo.
    set /p choice=Enter choice:
    if "%choice%"=="1" (
        start "" simple_client.exe
    )
) else (
    echo.
    echo ERROR: Build failed!
)

pause
