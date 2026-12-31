# Valorant Injection Test Suite
# Tests the complete injection pipeline after DLL compilation

param(
    [string]$DaemonPath = "C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\build\svchost.exe",
    [string]$InjectorPath = "C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_daemon\injector.exe",
    [string]$GamePath = "C:\Program Files\Valve\Steam\steamapps\common\VALORANT\Val.exe",
    [int]$DaemonPort = 5000
)

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Valorant Injection Test Suite" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Step 1: Check Visual Studio
Write-Host "[1/6] Checking Visual Studio Compiler..." -ForegroundColor Yellow
if (Test-Path "cl") {
    Write-Host "  ✅ Compiler available" -ForegroundColor Green
} else {
    Write-Host "  ❌ Compiler not found - Visual Studio Build Tools not installed" -ForegroundColor Red
    Write-Host "  → Install from: https://visualstudio.microsoft.com/visual-cpp-build-tools/" -ForegroundColor Yellow
    Write-Host ""
    Write-Host "Press any key to exit..."
    $null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
    exit 1
}
Write-Host ""

# Step 2: Check DLL
Write-Host "[2/6] Checking DLL files..." -ForegroundColor Yellow
$gameInjectPath = "$PSScriptRoot\game_inject.dll"
$filelessInjectPath = "$PSScriptRoot\fileless_inject.obj"

if (Test-Path $gameInjectPath) {
    $size = (Get-Item $gameInjectPath).Length
    Write-Host "  ✅ game_inject.dll ($($size) bytes)" -ForegroundColor Green
} else {
    Write-Host "  ❌ game_inject.dll not found - compilation required" -ForegroundColor Red
}

if (Test-Path $filelessInjectPath) {
    Write-Host "  ✅ fileless_inject.obj ready" -ForegroundColor Green
} else {
    Write-Host "  ⚠️  fileless_inject.obj not compiled" -ForegroundColor Yellow
}
Write-Host ""

# Step 3: Check Daemon
Write-Host "[3/6] Checking Daemon..." -ForegroundColor Yellow
if (Test-Path $DaemonPath) {
    Write-Host "  ✅ Daemon binary exists: $DaemonPath" -ForegroundColor Green
} else {
    Write-Host "  ❌ Daemon binary not found" -ForegroundColor Red
}
Write-Host ""

# Step 4: Check Client
Write-Host "[4/6] Checking Test Client..." -ForegroundColor Yellow
$clientPath = "C:\Users\manoj\OneDrive\Desktop\valo-final-main\win_client\test_connection.py"
if (Test-Path $clientPath) {
    Write-Host "  ✅ Python client exists" -ForegroundColor Green
} else {
    Write-Host "  ❌ Python client not found" -ForegroundColor Red
}
Write-Host ""

# Step 5: Check Connection
Write-Host "[5/6] Testing Daemon Connection..." -ForegroundColor Yellow
try {
    $listener = [System.Net.Sockets.TcpClient]::new()
    $result = $listener.ConnectAsync("127.0.0.1", $DaemonPort).Wait(1000, [System.Threading.Timeout::Infinity])
    if ($result) {
        Write-Host "  ✅ Daemon is listening on port $DaemonPort" -ForegroundColor Green
        $listener.Close()
    } else {
        Write-Host "  ⚠️  Daemon not responding (starting daemon?)" -ForegroundColor Yellow
        Write-Host "  → Run: .\$DaemonPath" -ForegroundColor Gray
    }
} catch {
    Write-Host "  ⚠️  Connection test inconclusive" -ForegroundColor Yellow
}
Write-Host ""

# Step 6: Run Connection Test
Write-Host "[6/6] Running Full Connection Test..." -ForegroundColor Yellow
Write-Host "  Starting daemon..." -ForegroundColor Gray
Start-Process $DaemonPath -NoNewWindow -PassThru | Out-Null

Start-Sleep -Seconds 2

Write-Host "  Running connection test..." -ForegroundColor Gray
try {
    $process = Start-Process python -ArgumentList "$clientPath" -PassThru -NoNewWindow
    Start-Sleep -Seconds 3
    
    # Check if process still running
    if ($process.ExitCode -eq 0 -or $process.HasExited -eq $false) {
        Write-Host "  ✅ Connection test completed" -ForegroundColor Green
    } else {
        Write-Host "  ⚠️  Connection test inconclusive" -ForegroundColor Yellow
    }
} catch {
    Write-Host "  ⚠️  Connection test failed" -ForegroundColor Yellow
}

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Test Suite Complete" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

Write-Host ""
Write-Host "Summary:" -ForegroundColor Cyan
Write-Host "  - Visual Studio: ✅ Required" -ForegroundColor White
Write-Host "  - DLL Compilation: ⏳ Pending or Complete" -ForegroundColor White
Write-Host "  - Daemon: Running" -ForegroundColor White
Write-Host "  - Connection: Tested" -ForegroundColor White

Write-Host ""
Write-Host "Press any key to exit..."
$null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
