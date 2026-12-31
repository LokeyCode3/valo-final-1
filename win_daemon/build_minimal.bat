@echo off
cd /d C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
cl /c /Fe:build\game_inject.obj /DWIN32 /DWINVER:0x600 /EHsc game_inject_fixed.c
if errorlevel 1 goto fail
echo Object created
cl /Fe:build\game_inject.dll /link /DLL /SUBSYSTEM:CONSOLE build\game_inject.obj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib
if errorlevel 1 goto fail
echo DLL created
dir build\game_inject.dll
goto success
:fail
echo Build failed
exit /b 1
:success
