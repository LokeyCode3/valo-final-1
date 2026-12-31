@echo off
setlocal enabledelayedexpansion

REM Build game_inject.dll with Visual Studio 2022

REM Step 1: Source the Visual Studio environment
set VS_PATH="C:\Program Files\Microsoft Visual Studio\2022\Community"
if exist "%VS_PATH%\VC\Auxiliary\Build\vcvarsall.bat" (
    echo [INFO] Found Visual Studio environment...
    call "%VS_PATH%\VC\Auxiliary\Build\vcvarsall.bat" x64
    echo [INFO] Environment initialized
) else (
    echo [INFO] Using direct cl.exe path...
)

REM Step 2: Create build directory if needed
set BUILD_DIR="C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\build"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd /d "%BUILD_DIR%"

REM Step 3: Compile C file to object
echo [INFO] Compiling game_inject_fixed.c to object file...
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\cl.exe" /c /Fe:game_inject.obj /DWIN32 /DWINVER=0x600 /EHsc /DWIN32_LEAN_AND_MEAN /I.. /I../../shared /I../shield "C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\game_inject_fixed.c"
if errorlevel 1 (
    echo [ERROR] Compilation failed
    del /q game_inject.obj 2>nul
    exit /b 1
)
echo [OK] Object file created: game_inject.obj

REM Step 4: Link object to DLL
echo [INFO] Linking to DLL...
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\cl.exe" /Fe:game_inject.dll /link /DLL /SUBSYSTEM:CONSOLE game_inject.obj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib
if errorlevel 1 (
    echo [ERROR] Linking failed
    del /q game_inject.obj 2>nul
    exit /b 1
)
echo [OK] DLL created: game_inject.dll

echo.
echo [SUCCESS] Build completed!
echo DLL location: %~dp0game_inject.dll
dir game_inject.dll

endlocal
