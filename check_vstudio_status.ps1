# Monitor Visual Studio Build Tools installation
# Checks if cl compiler is available

Write-Host "Checking Visual Studio Build Tools Status..." -ForegroundColor Cyan

# Check for compiler
$clPath = (Get-Command cl -ErrorAction SilentlyContinue).Source
if ($clPath) {
    Write-Host "✅ SUCCESS: Visual Studio Build Tools installed!" -ForegroundColor Green
    Write-Host "   Compiler location: $clPath" -ForegroundColor Green
    Write-Host ""
    Write-Host "You can now compile the DLL. Run:" -ForegroundColor Cyan
    Write-Host "   cd win_daemon" -ForegroundColor Yellow
    Write-Host "   .\build_dll_clean.bat" -ForegroundColor Yellow
    exit 0
} else {
    Write-Host "⏳ Still installing..." -ForegroundColor Yellow
    Write-Host ""
    Write-Host "Waiting 30 seconds, then checking again..." -ForegroundColor Gray
    
    Start-Sleep -Seconds 30
    . $PSCommandPath
}
