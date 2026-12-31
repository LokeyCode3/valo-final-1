# Build game_inject.dll from game_inject_fixed.c

$cl = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\bin\Hostx64\x64\cl.exe'
$src = 'game_inject_fixed.c'
$outobj = 'build\game_inject.obj'
$outdll = 'build\game_inject.dll'

# Create build directory if it doesn't exist
if (-not (Test-Path "build")) {
    New-Item -ItemType Directory -Path "build" -Force | Out-Null
}

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Building game_inject.dll" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan

# Set environment variables for current process scope
[System.Environment]::SetEnvironmentVariable("INCLUDE", 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\include', [System.EnvironmentVariableTarget]::Process)
[System.Environment]::SetEnvironmentVariable("LIB", 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025\lib', [System.EnvironmentVariableTarget]::Process)

Write-Host "Compiling $src to $outobj..." -ForegroundColor Yellow

# Compile to object file - use the cl.exe directly
& "$cl" /c /Fe:$outobj /DWIN32 /DWINVER:0x600 /EHsc /DWIN32_LEAN_AND_MEAN $src
$exitCode = $LASTEXITCODE
if ($exitCode -ne 0) {
    Write-Host "ERROR: Compilation failed with exit code $exitCode" -ForegroundColor Red
    Write-Host "Please check the cl.exe path and INCLUDE/LIB paths" -ForegroundColor Red
    exit 1
}

Write-Host "[OK] Object file created" -ForegroundColor Green

Write-Host "Linking to DLL..." -ForegroundColor Yellow

# Link to DLL
& "$cl" /Fe:$outdll /link /DLL /SUBSYSTEM:CONSOLE $outobj kernel32.lib user32.lib gdi32.lib ws2_32.lib bcrypt.lib
$exitCode = $LASTEXITCODE
if ($exitCode -ne 0) {
    Write-Host "ERROR: Linking failed with exit code $exitCode" -ForegroundColor Red
    Remove-Item $outobj -ErrorAction SilentlyContinue
    exit 1
}

Write-Host "[OK] DLL created successfully!" -ForegroundColor Green
Write-Host ""
Write-Host "Build completed!" -ForegroundColor Green
Write-Host "DLL location: $outdll" -ForegroundColor Green
Get-ChildItem $outdll | Select-Object Name, Length, LastWriteTime
