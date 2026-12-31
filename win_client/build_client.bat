@echo off
echo Building Valorant Client...
echo.

REM Check if MinGW is available
where gcc >nul 2>&1
if %errorlevel% neq 0 (
    echo Error: MinGW (gcc) is not found!
    echo Please install MinGW-w64 from: https://mingw-w64.org/
    echo Or use MSYS2 from: https://www.msys2.org/
    pause
    exit /b 1
)

echo Compiling main.c...
gcc -Wall -O2 -mwindows -o valorant_client.exe main.c -I../shared -lws2_32 -lbcrypt -lopengl32

if %errorlevel% equ 0 (
    echo.
    echo Build successful!
    echo Run valorant_client.exe to connect to the daemon.
    echo.
    pause
) else (
    echo.
    echo Build failed! Check the error messages above.
    pause
)
