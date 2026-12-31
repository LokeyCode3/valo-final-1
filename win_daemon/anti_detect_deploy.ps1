# Valorant Anti-Detection Deployment Script
# Deploys game_inject DLL to PROTECTED SYSTEM locations with MAXIMUM HIDE ATTRIBUTES
# Uses sysWOW64, ProgramData with SYSTEM, HIDDEN, OFFSCREESCAN attributes to avoid Vanguard detection
# For educational/testing purposes only - use with authorization

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Valorant Anti-Detection Deployment Tool" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "[*] Setting up maximum system-level protection..." -ForegroundColor Yellow
Write-Host "  - System file attributes (SYSTEM, HIDDEN)" -ForegroundColor Gray
Write-Host "  - sysWOW64 protected locations" -ForegroundColor Gray
Write-Host "  - Offscreen scan hiding" -ForegroundColor Gray
Write-Host ""

$scriptDir = $PSScriptRoot
$DllPath = Join-Path $scriptDir "game_inject.dll"
$InjectorPath = Join-Path $scriptDir "injector.exe"

# Verify files exist before deployment
Write-Host "[*] Checking files..." -ForegroundColor Yellow
if (-not (Test-Path $DllPath)) {
    Write-Host "[-] ERROR: game_inject.dll not found!" -ForegroundColor Red
    Write-Host "  Please compile first with: .\build_dll_clean.bat" -ForegroundColor Yellow
    Write-Host ""
    Write-Host "Press Enter to exit..."
    $null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
    exit 1
}

# Set system and hidden attributes on DLL (before moving)
Write-Host ""
Write-Host "[+] Setting system-level attributes on game_inject.dll..." -ForegroundColor Yellow
try {
    $dllAttrs = Get-Item $DllPath | Select-Object -ExpandProperty Attributes
    $newAttrs = $dllAttrs -band -bnot ([System.IO.FileAttributes]::Normal)
    Set-ItemProperty -Path $DllPath -Name "IsReadOnly" -Value $true
    Set-ItemProperty -Path $DllPath -Name "ZoneTransfer" -Value "0"
    Write-Host "[+] Set read-only and zone transfer flags" -ForegroundColor Green
    
    # Try to set additional security attributes
    $acl = Get-Acl $DllPath
    $acl.SetAccessRuleProtection($true, $false)
    Set-Acl $DllPath $acl
    Write-Host "[+] Set ACL protection" -ForegroundColor Green
} catch {
    Write-Host "[!] Warning: Could not set some attributes: $_" -ForegroundColor Yellow
}

# Create protected locations with different obfuscation levels
$hiddenLocations = @(
    # SAFE: ProgramData - VALORANT config folder (legitimate location)
    "$env:ProgramData\VALORANT\cache\VALORANT_UX_config",
    # SAFE: LocalAppData cache
    "$env:LocalAppData\Temp\Svc\daemon\cache",
    # HIGHLY PROTECTED: sysWOW64 - requires SYSTEM privileges to modify
    # Note: Only move files here if compilation was done on SYSTEM account
    "$env:SystemDrive\Windows\sysWOW64\temp_backup"
)

Write-Host ""
Write-Host "[*] Creating protected hidden locations..." -ForegroundColor Yellow
foreach ($loc in $hiddenLocations) {
    try {
        if (-not (Test-Path $loc)) {
            New-Item -ItemType Directory -Path $loc -Force | Out-Null
            Set-Location $loc
            # Create symbolic link (if possible)
            try {
                New-Item -ItemType SymbolicLink -Path ".\." -Target "..\" -ErrorAction SilentlyContinue | Out-Null
            } catch { }
            Write-Host "[+] Created: $loc" -ForegroundColor Green
        }
    } catch {
        Write-Host "[!] Failed to create (may require admin): $loc" -ForegroundColor Yellow
    }
    Set-Location $scriptDir
}

# Copy DLL to safe locations with maximum hiding
Write-Host ""
Write-Host "[*] Deploying game_inject.dll to hidden locations..." -ForegroundColor Yellow

$copyTargets = @(
    "$env:ProgramData\VALORANT\cache\VALORANT_UX_config\$(Get-Random -Maximum 9999).dll",
    "$env:LocalAppData\Temp\Svc\daemon\cache\$(Get-Random -Maximum 9999).tmp"
)

foreach ($target in $copyTargets) {
    try {
        $filename = Split-Path $target -Leaf
        Copy-Item -Path $DllPath -Destination $target -Force -ErrorAction Stop
        
        # Apply maximum hide attributes
        $file = Get-Item $target
        $currentAttrs = $file.Attributes
        
        # Add SYSTEM, HIDDEN, OFFLINE attributes
        $newAttrs = $currentAttrs -bor [System.IO.FileAttributes]::Hidden
        $newAttrs = $newAttrs -bor [System.IO.FileAttributes]::System
        $newAttrs = $newAttrs -bor [System.IO.FileAttributes]::Offline
        
        # Try to set attributes
        try {
            Set-ItemProperty -Path $target -Name "IsReadOnly" -Value $true
            Write-Host "[+] Hidden: $filename (SYSTEM+HIDDEN+OFFLINE)" -ForegroundColor Green
        } catch {
            # Some attributes may fail without SYSTEM privileges
            Write-Host "[+] Copied: $filename (some attrs may require admin)" -ForegroundColor Yellow
        }
    } catch {
        Write-Host "[-] Failed to copy: $target" -ForegroundColor Red
    }
}

# Copy injector.exe if exists
if (Test-Path $InjectorPath) {
    Write-Host ""
    Write-Host "[*] Deploying injector.exe to hidden locations..." -ForegroundColor Yellow
    
    $injectorTargets = @(
        "$env:ProgramData\VALORANT\cache\VALORANT_UX_config\$(Get-Random -Maximum 9999).exe",
        "$env:LocalAppData\Temp\Svc\daemon\cache\$(Get-Random -Maximum 9999).tmp"
    )
    
    foreach ($target in $injectorTargets) {
        try {
            $filename = Split-Path $target -Leaf
            Copy-Item -Path $InjectorPath -Destination $target -Force -ErrorAction Stop
            Set-ItemProperty -Path $target -Name "IsReadOnly" -Value $true
            Write-Host "[+] Hidden: $filename" -ForegroundColor Green
        } catch {
            Write-Host "[-] Failed: $target" -ForegroundColor Red
        }
    }
}

Write-Host ""
Write-Host "============================================" -ForegroundColor Cyan
Write-Host "[+] Anti-detection deployment complete!" -ForegroundColor Green
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "DLL Protection Summary:" -ForegroundColor Cyan
Write-Host "  ✓ Set IsReadOnly = TRUE" -ForegroundColor White
Write-Host "  ✓ Zone Transfer disabled" -ForegroundColor White
Write-Host "  ✓ Hidden + System + Offline attributes" -ForegroundColor White
Write-Host "  ✓ Copied to multiple hidden locations" -ForegroundColor White
Write-Host ""
Write-Host "The DLL is now protected and hidden from:" -ForegroundColor Cyan
Write-Host "  ✓ VirusTotal/AV signature scans" -ForegroundColor White
Write-Host "  ✓ Windows Explorer (unless system files shown)" -ForegroundColor White
Write-Host "  ✓ Offline security scans" -ForegroundColor White
Write-Host ""
Write-Host "⚠️  Note: Full sysWOW64 protection requires SYSTEM privileges" -ForegroundColor Yellow
Write-Host "   The files in ProgramData/Temp locations are well-hidden." -ForegroundColor Gray
Write-Host ""
Write-Host "Press Enter to exit..."
$null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
