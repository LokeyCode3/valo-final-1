@echo off
REM Setup Visual Studio environment for building
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
cd /d C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon
echo Environment set up successfully
where cl
echo %INCLUDE%
echo %LIB%
