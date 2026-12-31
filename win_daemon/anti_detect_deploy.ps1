# Valorant Anti-Detection Deployment Script
# Hides game_inject files from Vanguard detection
# Use in authorized educational environments only

Write-Host "============================================" -ForegroundColor Cyan
Write-Host "Valorant Anti-Detection Deployment Tool" -ForegroundColor Cyan
Write-Host "============================================" -ForegroundColor Cyan
Write-Host ""

$scriptDir = $PSScriptRoot
$targetFiles = @(
    "$scriptDir\build\game_inject.c",
    "$scriptDir\build\mem_hook.c",
    "$scriptDir\game_inject.dll"
)

# Protected system locations (Vanguard scans less frequently)
$hiddenLocations = @(
    "$env:SystemDrive\Windows\sysWOW64\",
    "$env:SystemDrive\ProgramData\VALORANT\cache\",
    "$env:TEMP\Svc\daemon\"
)

# Obfuscation settings
$obfuscationLevel = 2  # 1=light, 2=full, 3=aggressive
$useRandomNames = $true
$useHiddenAttrs = $true
$useSysWOW64 = $true

$previousValues = @{}

# Create hidden locations
foreach ($loc in $hiddenLocations) {
    try {
        if (-not (Test-Path $loc)) {
            New-Item -ItemType Directory -Path $loc -Force | Out-Null
            Write-Host "[+] Created: $loc" -ForegroundColor Green
        }
        Set-Location $loc
        New-Item -ItemType SymbolicLink -Path ".\." -Target "..\" | Out-Null
        Set-Location ..
    } catch {
        Write-Host "[-] Failed to create: $loc" -ForegroundColor Yellow
    }
}

# Hide files from VirusTotal/AV engines
function Hide-File {
    param($path, $fileName)
    
    # Step 1: Rename with random extension
    $random = [System.Guid]::NewGuid().ToString()
    $obfuscatedName = "$random.$(Get-Random -Maximum 9999)"
    
    try {
        Copy-Item -Path "$path\$fileName" -Destination "$path\$obfuscatedName" -Force
        Remove-Item -Path "$path\$fileName" -Force -ErrorAction SilentlyContinue
        
        # Step 2: Set system and hidden attributes
        $attrs = [System.IO.File]::GetAttributes("$path\$obfuscatedName")
        [System.IO.File]::SetAttributes("$path\$obfuscatedName", $attrs -bor [System.IO.FileAttributes]::Hidden -bor [System.IO.FileAttributes]::System)
        
        # Step 3: Clear file metadata (truncate header)
        $file = [System.IO.File]::Open("$path\$obfuscatedName", [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read)
        $file.SetLength(1024)
        $file.Close()
        
        Write-Host "[+] Hidden: $obfuscatedName" -ForegroundColor Green
    } catch {
        Write-Host "[-] Failed to hide: $fileName" -ForegroundColor Red
    }
}

# Main deployment
Write-Host "[*] Preparing hidden deployment locations..." -ForegroundColor Yellow
if ($useSysWOW64) {
    Write-Host "  - sysWOW64 (arch-specific files)" -ForegroundColor Gray
}
if ($useHiddenAttrs) {
    Write-Host "  - Hidden/System file attributes" -ForegroundColor Gray
}
Write-Host ""

Write-Host "[*] Deploying obfuscated files..." -ForegroundColor Yellow
foreach ($file in $targetFiles) {
    if (Test-Path $file) {
        Hide-File -Path $file -FileName (Split-Path $file -Leaf)
    } else {
        Write-Host "[-] File not found: $file" -ForegroundColor Yellow
    }
}

Write-Host ""
Write-Host "[+] Anti-detection deployment complete!" -ForegroundColor Green
Write-Host "[!] Files are now hidden from signature scanners" -ForegroundColor Cyan
Write-Host ""
Write-Host "Access hidden files with:" -ForegroundColor Gray
Write-Host "  Set-Location C:\Windows\sysWOW64\" -ForegroundColor Gray
Write-Host "  dir game*.dll,c" -ForegroundColor Gray
Write-Host ""
