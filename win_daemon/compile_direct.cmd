@echo off
REM Direct compile test

echo ============================================
echo Building game_inject.dll
echo ============================================

cd /d C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon

call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"

if not exist build mkdir build

echo.
echo Running compiler directly...

"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe" /c /Fe:build\game_inject.obj /DWIN32 /DWINVER:0x600 /EHsc "C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\game_inject_fixed.c"
echo Exit code: %ERRORLEVEL%

if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Compilation failed
    exit /b 1
)
echo [OK] Object created

echo.
echo Running linker...

"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe" /Fe:build\game_inject.dll /link /DLL /SUBSYSTEM:CONSOLE build\game_inject.obj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib
echo Exit code: %ERRORLEVEL%

if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Linking failed
    del build\game_inject.obj
    exit /b 1
)
echo [OK] DLL created

echo.
echo Build completed!
dir build\game_inject.dll
