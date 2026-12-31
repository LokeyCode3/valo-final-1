# Compile game_inject.dll using cl.exe

# Use the correct cl.exe path from Visual Studio 2022 Community
$vsPath = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe"

# Get the script directory (this file's location)
$SCRIPTDIR = Split-Path -Parent $MyInvocation.MyCommand.Path

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Building game_inject.dll" -ForegroundColor Cyan
Write-Host "Using cl.exe at: $vsPath" -ForegroundColor Yellow
Write-Host "Script directory: $SCRIPTDIR" -ForegroundColor Yellow
Write-Host "============================================" -ForegroundColor Cyan

# Verify cl.exe exists
if (-not (Test-Path $vsPath)) {
    Write-Host "ERROR: cl.exe not found at $vsPath" -ForegroundColor Red
    exit 1
}

# Set environment variables
$env:INCLUDE = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\include"
$env:LIB = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\lib"

# Create build directory
$buildDir = Join-Path $SCRIPTDIR "build"
if (-not (Test-Path $buildDir)) {
    New-Item -ItemType Directory -Path $buildDir -Force | Out-Null
}

Write-Host "Compiling game_inject_fixed.c..." -ForegroundColor Yellow
Write-Host "Source file: $SCRIPTDIR\game_inject_fixed.c" -ForegroundColor Yellow
Write-Host "Output: $buildDir\game_inject.obj" -ForegroundColor Yellow

# Compile to object file
& $vsPath /c /Fe:$buildDir\game_inject.obj /DWIN32 /DWINVER:0x600 /EHsc "$SCRIPTDIR\game_inject_fixed.c"
$exitCode = $LASTEXITCODE

if ($exitCode -ne 0) {
    Write-Host "ERROR: Compilation failed with exit code $exitCode" -ForegroundColor Red
    exit 1
}

Write-Host "[OK] Object file created" -ForegroundColor Green

Write-Host "Linking to DLL..." -ForegroundColor Yellow

# Link to DLL
& $vsPath /Fe:$buildDir\game_inject.dll /link /DLL /SUBSYSTEM:CONSOLE $buildDir\game_inject.obj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib
$exitCode = $LASTEXITCODE

if ($exitCode -ne 0) {
    Write-Host "ERROR: Linking failed with exit code $exitCode" -ForegroundColor Red
    Remove-Item $buildDir\game_inject.obj -ErrorAction SilentlyContinue
    exit 1
}

Write-Host "[OK] DLL created successfully!" -ForegroundColor Green
Write-Host ""
Write-Host "Build completed!" -ForegroundColor Green
Write-Host "DLL location: $buildDir\game_inject.dll" -ForegroundColor Green
Get-ChildItem $buildDir\game_inject.dll | Select-Object Name, Length, LastWriteTime
