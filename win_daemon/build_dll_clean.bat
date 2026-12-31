@echo off
REM Valorant Game Injection DLL Build Script
REM Compiles game_inject.dll with anti-detection attributes
REM For educational purposes only

echo ============================================
echo Valorant Game Injection DLL Builder
echo ============================================
echo.

REM Check if Visual Studio compiler is available
where cl >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Visual Studio C++ compiler (cl.exe) not found in PATH!
    echo.
    echo Visual Studio might be installed but not ready.
    echo Please restart PowerShell/Command Prompt and try again.
    echo OR run: vcvarsall.bat x86_amd64
    echo.
    pause
    exit /b 1
)

echo [+] Visual Studio compiler found
echo.

REM Create build directory
if not exist build mkdir build
cd build

echo [+] Compiling game_inject.c...
cl /O2 /W3 /DWIN32 /DWINVER=0x600 /EHsc /DWIN32_LEAN_AND_MEAN ..\game_inject.c /Fe:game_inject.dll /Fo:game_inject.obj /link /SUBSYSTEM:CONSOLE

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Compilation failed!
    echo Check the output above for errors.
    pause
    exit /b 1
)

echo [OK] game_inject.dll compiled successfully
echo.

echo [+] Applying anti-detection attributes...
attrib +h +s game_inject.dll

if %ERRORLEVEL% EQU 0 (
    echo [OK] System and hidden attributes applied
) else (
    echo [WARN] Some attributes may require SYSTEM privileges
)

echo.
echo ============================================
echo Build Complete!
echo ============================================
echo.
echo Output: build\game_inject.dll
echo.
echo [IMPORTANT] The DLL is now hidden (System+Hidden attributes)
echo.
pause
