$ErrorActionPreference = 'SilentlyContinue'
# Look for Riot/Valorant registry keys
$hits = Get-ChildItem 'HKCU:\Software' | Where-Object { $_.PSChildName -match 'Riot|Valorant' }
foreach ($h in $hits) { "KEY: " + $h.Name }
# Valorant video settings live under HKCU:\Software\Riot Inc\VALORANT or similar; also check GameUserSettings
$paths = @(
  'HKCU:\Software\Riot Inc\VALORANT',
  'HKCU:\Software\Riot Inc',
  'HKCU:\Software\WOW6432Node\Riot Inc'
)
foreach ($p in $paths) {
  if (Test-Path $p) {
    "PROPS of $p :"
    (Get-ItemProperty $p).PSObject.Properties | Where-Object { $_.Name -notlike 'PS*' } | ForEach-Object { "  " + $_.Name + " = " + $_.Value }
  }
}
# Check localappdata config
$cfg = "$env:LOCALAPPDATA\VALORANT\Saved\Config"
if (Test-Path $cfg) { "CONFIG DIR: $cfg"; Get-ChildItem $cfg -Recurse -File | Select-Object -First 20 FullName }