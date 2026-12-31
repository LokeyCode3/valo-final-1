@echo off
set "CL=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe"
set "INCL=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\include"
set "LIB=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\lib"
echo Building with cl.exe...
"%CL%" /c /Fe:test_compile.obj /DWIN32 /DWINVER=0x600 /EHsc /DWIN32_LEAN_AND_MEAN "game_inject_fixed.c"
echo Compilation result: %ERRORLEVEL%
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Compilation failed
    exit /b 1
)
echo Success!
dir test_compile.obj
