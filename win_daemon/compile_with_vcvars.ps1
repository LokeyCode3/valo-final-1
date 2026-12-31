# Compile game_inject.dll using cl.exe with vcvars64.bat environment setup

# Path to Visual Studio compiler
$VSCL = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe"
$VCVARS = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"

# Get the script directory
$SCRIPTDIR = Split-Path -Parent $MyInvocation.MyCommand.Path

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Building game_inject.dll" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan

# Verify paths
if (-not (Test-Path $VSCL)) {
    Write-Host "ERROR: cl.exe not found at $VSCL" -ForegroundColor Red
    exit 1
}

if (-not (Test-Path $VCVARS)) {
    Write-Host "ERROR: vcvars64.bat not found at $VCVARS" -ForegroundColor Red
    exit 1
}

# Set environment variables for current process
[System.Environment]::SetEnvironmentVariable("INCLUDE", "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\include", [System.EnvironmentVariableTarget]::Process)
[System.Environment]::SetEnvironmentVariable("LIB", "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\lib", [System.EnvironmentVariableTarget]::Process)

# Create build directory
$buildDir = Join-Path $SCRIPTDIR "build"
if (-not (Test-Path $buildDir)) {
    New-Item -ItemType Directory -Path $buildDir -Force | Out-Null
}

Write-Host "Setting environment variables..." -ForegroundColor Yellow
Write-Host "INCLUDE = $env:INCLUDE" -ForegroundColor Yellow
Write-Host "LIB = $env:LIB" -ForegroundColor Yellow

Write-Host "Compiling game_inject_fixed.c..." -ForegroundColor Yellow
Write-Host "Source: $SCRIPTDIR\game_inject_fixed.c" -ForegroundColor Yellow
Write-Host "Output: $buildDir\game_inject.obj" -ForegroundColor Yellow

# Run compiler with /I flag to explicitly specify include path
& $VSCL /c /Fe:$buildDir\game_inject.obj /DWIN32 /DWINVER:0x600 /EHsc /I"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\include" "$SCRIPTDIR\game_inject_fixed.c"
$exitCode = $LASTEXITCODE

Write-Host "Compiler exit code: $exitCode" -ForegroundColor Yellow

if ($exitCode -ne 0) {
    Write-Host "ERROR: Compilation failed!" -ForegroundColor Red
    exit 1
}

Write-Host "[OK] Object file created" -ForegroundColor Green
Write-Host ""

Write-Host "Linking to DLL..." -ForegroundColor Yellow
Write-Host "Object: $buildDir\game_inject.obj" -ForegroundColor Yellow
Write-Host "Output: $buildDir\game_inject.dll" -ForegroundColor Yellow

# Run linker
& $VSCL /Fe:$buildDir\game_inject.dll /link /DLL /SUBSYSTEM:CONSOLE $buildDir\game_inject.obj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib
$exitCode = $LASTEXITCODE

Write-Host "Linker exit code: $exitCode" -ForegroundColor Yellow

if ($exitCode -ne 0) {
    Write-Host "ERROR: Linking failed!" -ForegroundColor Red
    Remove-Item $buildDir\game_inject.obj -ErrorAction SilentlyContinue
    exit 1
}

Write-Host "[OK] DLL created successfully!" -ForegroundColor Green
Write-Host ""
Write-Host "Build completed!" -ForegroundColor Green
Write-Host "DLL location: $buildDir\game_inject.dll" -ForegroundColor Green
Get-ChildItem $buildDir\game_inject.dll | Select-Object Name, Length, LastWriteTime
