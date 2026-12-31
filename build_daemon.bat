@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon
cl /O2 /W3 /DWIN32 /DWINVER=0x600 /EHsc /DWIN32_LEAN_AND_MEAN /I"..\..\shared" src\main.c /link ws2_32.lib bcrypt.lib user32.lib gdi32.lib /out:build\ValorantDaemon.exe