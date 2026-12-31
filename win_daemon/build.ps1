# Build game_inject.dll from game_inject_fixed.c using cl.exe
# This script uses cmd.exe to run vcvars64.bat and the compiler

$VSCL = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe"
$VCVARS = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
$SCRIPTDIR = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $SCRIPTDIR "build"

Write-Host "Starting build..." -ForegroundColor Cyan

# Run vcvars64.bat first to set up environment
Write-Host "Running vcvars64.bat..." -ForegroundColor Yellow
& $VCVARS

Write-Host "Environment variables set." -ForegroundColor Green
Write-Host "INCLUDE = $env:INCLUDE" -ForegroundColor Cyan
Write-Host "LIB = $env:LIB" -ForegroundColor Cyan

# Create build directory
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

# Compile the source file
Write-Host "Compiling game_inject_fixed.c..." -ForegroundColor Yellow
$cmd = '"C:\Windows\System32\cmd.exe" "/c" "cl.exe /c /Fe:' + $buildDir + '\game_inject.obj /DWIN32 /DWINVER:0x600 /EHsc game_inject_fixed.c"'
Write-Host "Command: $cmd" -ForegroundColor Cyan
& $cmd
$compileExit = $LASTEXITCODE

if ($compileExit -ne 0) {
    Write-Host "Compilation failed with exit code: $compileExit" -ForegroundColor Red
    Write-Host "Compiler output was redirected, check for errors above." -ForegroundColor Red
    exit 1
}

Write-Host "Compilation succeeded!" -ForegroundColor Green

# Link to DLL
Write-Host "Linking to DLL..." -ForegroundColor Yellow
$cmd2 = '"C:\Windows\System32\cmd.exe" /c "cl.exe /Fe:' + $buildDir + '\game_inject.dll /link /DLL /SUBSYSTEM:CONSOLE ' + $buildDir + '\game_inject.obj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib"'
Write-Host "Command: $cmd2" -ForegroundColor Cyan
& $cmd2
$linkExit = $LASTEXITCODE

if ($linkExit -ne 0) {
    Write-Host "Linking failed with exit code: $linkExit" -ForegroundColor Red
    Remove-Item $buildDir\game_inject.obj -ErrorAction SilentlyContinue
    exit 1
}

Write-Host "Linking succeeded!" -ForegroundColor Green
Write-Host "Build completed!" -ForegroundColor Green
Write-Host "DLL location: $($buildDir)\game_inject.dll" -ForegroundColor Green
Get-ChildItem $buildDir\game_inject.dll | Select-Object Name, Length, LastWriteTime
