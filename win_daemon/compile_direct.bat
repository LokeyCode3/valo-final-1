@echo off
setlocal enabledelayedexpansion

REM Set environment variables for current shell session
set INCLUDE=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\include
set LIB=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\lib

echo [INFO] Setting environment variables...
echo INCLUDE=%INCLUDE%
echo LIB=%LIB%

echo.
echo [INFO] Compiling game_inject_fixed.c...

"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe" /c /Fe:build\game_inject.obj /DWIN32 /DWINVER:0x600 /EHsc /DWIN32_LEAN_AND_MEAN game_inject_fixed.c

echo.
echo [INFO] Exit code: %ERRORLEVEL%

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Compilation failed
    exit /b 1
)

echo [OK] Object file created
dir build\game_inject.obj

REM Link to DLL
echo.
echo [INFO] Linking to DLL...

"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe" /Fe:build\game_inject.dll /link /DLL /SUBSYSTEM:CONSOLE build\game_inject.obj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib

echo.
echo [INFO] Exit code: %ERRORLEVEL%

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Linking failed
    exit /b 1
)

echo [OK] DLL created successfully!
dir build\game_inject.dll

endlocal
