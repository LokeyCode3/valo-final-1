@echo off
REM Compile game_inject_fixed.c to DLL using cl.exe with vcvars64.bat

cd /d C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon

echo ============================================
echo Building game_inject.dll
echo ============================================

call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"

echo Source file: game_inject_fixed.c
echo Output: build\game_inject.dll

if not exist build mkdir build

echo.
echo Compiling...

cl.exe /c /Fe:build\game_inject.obj /DWIN32 /DWINVER:0x600 /EHsc game_inject_fixed.c
if errorlevel 1 (
    echo ERROR: Compilation failed
    exit /b 1
)
echo [OK] Object created

echo.
echo Linking...

cl.exe /Fe:build\game_inject.dll /link /DLL /SUBSYSTEM:CONSOLE build\game_inject.obj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib
if errorlevel 1 (
    echo ERROR: Linking failed
    del build\game_inject.obj
    exit /b 1
)
echo [OK] DLL created

echo.
echo Build completed!
echo DLL location: build\game_inject.dll
dir build\game_inject.dll
