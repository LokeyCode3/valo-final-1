$c = Get-NetTCPConnection -LocalPort 5000 -State Listen -ErrorAction SilentlyContinue
if ($c) { "PORT 5000 LISTENING by PID " + ($c.OwningProcess | Select-Object -Unique) } else { "PORT 5000 NOT LISTENING" }
$v = Get-Process VALORANT -ErrorAction SilentlyContinue
if ($v) { "VALORANT running PID " + ($v.Id -join ',') } else { "VALORANT not running" }
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class W {
    public delegate bool E(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumWindows(E c, IntPtr l);
    [DllImport("user32.dll")] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
}
"@
$found = @()
$cb = [W+E]{
    param($h, $l)
    $sb = New-Object System.Text.StringBuilder 256
    [void][W]::GetWindowText($h, $sb, 256)
    $cn = New-Object System.Text.StringBuilder 256
    [void][W]::GetClassName($h, $cn, 256)
    if ($cn.ToString() -eq 'ValoStealthOverlay' -or $sb.ToString() -like '*Stealth*') {
        $script:found += ("CLASS=" + $cn.ToString() + " TITLE=" + $sb.ToString() + " VISIBLE=" + [W]::IsWindowVisible($h))
    }
    return $true
}
[void][W]::EnumWindows($cb, [IntPtr]::Zero)
if ($found.Count -eq 0) { "No overlay window found" } else { $found }