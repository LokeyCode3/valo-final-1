@echo off
REM Build game_inject.dll from game_inject_fixed.c
setlocal enabledelayedexpansion

echo ============================================
echo Building game_inject.dll
echo ============================================

REM Set Visual Studio environment variables
set INCLUDE="C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\include";C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\Microsoft\VC\v140\include;%INCLUDE%
set LIB="C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\lib";%LIB%

REM Path to cl.exe
set CL="C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe"

REM Create build directory
mkdir build 2>nul

REM Compile to object file
echo Compiling game_inject_fixed.c...
"%CL%" /c /Fe:build\game_inject.obj /DWIN32 /DWINVER=0x600 /EHsc /DWIN32_LEAN_AND_MEAN "game_inject_fixed.c" > build\compile.log 2>&1

echo Compile exit code: %ERRORLEVEL%

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Compilation failed!
    type build\compile.log
    exit /b 1
)

echo [OK] Object file created

REM Link to DLL
echo Linking to DLL...
"%CL%" /Fe:build\game_inject.dll /link /DLL /SUBSYSTEM:CONSOLE build\game_inject.obj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib > build\link.log 2>&1

echo Link exit code: %ERRORLEVEL%

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Linking failed!
    type build\link.log
    del /q build\game_inject.obj
    exit /b 1
)

echo [OK] DLL created successfully!
echo.
echo Build completed!
echo DLL location: build\game_inject.dll
dir /b build\game_inject.dll

endlocal
