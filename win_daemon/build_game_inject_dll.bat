@echo off
setlocal
set CL_PATH=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\cl.exe
set OUTDIR=C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\build

echo Building game_inject.dll...
%CL_PATH% /c /Fe=%OUTDIR%\game_inject.obj /DWIN32 /DWINVER=0x600 /EHsc /DWIN32_LEAN_AND_MEAN /I.. /I../../shared /I../shield "C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\game_inject.c"

if errorlevel 1 (
    echo [FAIL] Compilation failed
    del /q "%OUTDIR%\game_inject.obj" 2>nul
    exit /b 1
)

echo [OK] Object file created

%CL_PATH% /Fe=%OUTDIR%\game_inject.dll /link /SUBSYSTEM:CONSOLE /DLL "%OUTDIR%\game_inject.obj" kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib

if errorlevel 1 (
    echo [FAIL] Linking failed
    del /q "%OUTDIR%\game_inject.obj" 2>nul
    exit /b 1
)

echo [OK] DLL created: %OUTDIR%\game_inject.dll
dir "%OUTDIR%\game_inject.dll"
endlocal
