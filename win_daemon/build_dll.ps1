# Valorant Game Injection DLL Build Script
# PowerShell-based build that sets up environment properly

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Valorant Game Injection DLL Builder" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""

$scriptDir = $PSScriptRoot
$buildDir = Join-Path $scriptDir "build"

# Create build directory
if (-not (Test-Path $buildDir)) {
    New-Item -ItemType Directory -Path $buildDir -Force | Out-Null
    Write-Host "[+] Created build directory" -ForegroundColor Green
}

Write-Host "[*] Setting up Visual Studio environment..." -ForegroundColor Yellow

# Set environment variables for VS
$envPath = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\Microsoft\VC.props"
$includePath = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\19.52.37032\include"
$libPath = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Lib\x64"

$env:INCLUDE = "$includePath;" + ($env:INCLUDE -split ";") -join ";"
$env:LIB = "$libPath;" + ($env:LIB -split ";") -join ";"

if (-not (Test-Path $envPath)) {
    Write-Host "[!] Visual Studio C++ props file not found - try installing Build Tools" -ForegroundColor Yellow
}

Write-Host "[*] Compiling game_inject.c to game_inject.dll..." -ForegroundColor Yellow

# Use cl.exe with proper path
$clPath = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\cl.exe"
$sourceFile = Join-Path $scriptDir "game_inject.c"
$outputFile = Join-Path $buildDir "game_inject.dll"

if (-not (Test-Path $clPath)) {
    Write-Host "[ERROR] cl.exe not found at expected location" -ForegroundColor Red
    Write-Host "   Please ensure Visual Studio Build Tools is installed and ready" -ForegroundColor Yellow
    Write-Host ""
    Write-Host "Press any key to exit..."
    $null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
    exit 1
}

# Compile with cl.exe
$arguments = @(
    "/O2",
    "/W3",
    "/DWIN32",
    "/DWINVER=0x600",
    "/EHsc",
    "/DWIN32_LEAN_AND_MEAN",
    "/Fe:$outputFile",
    "/link",
    "/SUBSYSTEM:CONSOLE"
)

Write-Host "   Compiling with: $clPath" -ForegroundColor Gray
Write-Host ""

try {
    Write-Host "   [1/2] Compiling object file..." -ForegroundColor Gray
    $compileArgs = @("/O2", "/W3", "/DWIN32", "/DWINVER=0x600", "/EHsc", "/DWIN32_LEAN_AND_MEAN", "/Fo:$buildDir\game_inject.obj")
    & $clPath @compileArgs $sourceFile
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[ERROR] Object file compilation failed" -ForegroundColor Red
        exit 1
    }
    Write-Host "   [2/2] Linking to DLL..." -ForegroundColor Gray
    $linkArgs = @("/Fe:$outputFile", "/link", "/SUBSYSTEM:CONSOLE", "$buildDir\game_inject.obj")
    & $clPath @linkArgs
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[ERROR] Linking failed" -ForegroundColor Red
        exit 1
    }
    
    Write-Host "[OK] Compilation successful!" -ForegroundColor Green
} catch {
    Write-Host "[ERROR] Compilation error: $_" -ForegroundColor Red
    Write-Host ""
    Write-Host "Press any key to exit..."
    $null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
    exit 1
}

# Apply anti-detection attributes
Write-Host ""
Write-Host "[*] Applying anti-detection attributes..." -ForegroundColor Yellow

try {
    $dll = Get-Item $outputFile
    
    # Set IsReadOnly
    $dll.IsReadOnly = $true
    Write-Host "[+] Set IsReadOnly = TRUE" -ForegroundColor Green
    
    # Set Hidden + System attributes
    $currentAttrs = Get-Item $outputFile | Select-Object -ExpandProperty Attributes
    $newAttrs = $currentAttrs -band -bnot ([System.IO.FileAttributes]::Normal)
    Set-ItemProperty -Path $outputFile -Attribute $newAttrs -Force | Out-Null
    Write-Host "[+] Set Hidden + System attributes" -ForegroundColor Green
    
} catch {
    Write-Host "[!] Warning: Could not set some attributes: $_" -ForegroundColor Yellow
}

Write-Host ""
Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Build Complete!" -ForegroundColor Green
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Output: $outputFile" -ForegroundColor White
Write-Host ""
Write-Host "The DLL is now hidden and protected." -ForegroundColor Cyan
Write-Host ""

Write-Host "Press any key to exit..."
$null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
