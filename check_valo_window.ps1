$ErrorActionPreference = 'SilentlyContinue'
Add-Type @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class W2 {
    public delegate bool E(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumWindows(E c, IntPtr l);
    [DllImport("user32.dll")] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern uint GetWindowLong(IntPtr h, int idx);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
}
"@
$GWL_STYLE = -16
$results = @()
$cb = [W2+E]{
    param($h, $l)
    $sb = New-Object System.Text.StringBuilder 256
    [void][W2]::GetWindowText($h, $sb, 256)
    $title = $sb.ToString()
    if ($title -like '*VALORANT*' -or $title -like '*Valorant*') {
        $style = [W2]::GetWindowLong($h, $GWL_STYLE)
        $r = New-Object W2+RECT
        [void][W2]::GetWindowRect($h, [ref]$r)
        $pid2 = 0
        [void][W2]::GetWindowThreadProcessId($h, [ref]$pid2)
        $script:results += ("TITLE='" + $title + "' PID=" + $pid2 + " STYLE=0x" + $style.ToString('X8') + " RECT=" + $r.L + "," + $r.T + "," + $r.R + "," + $r.B + " VISIBLE=" + [W2]::IsWindowVisible($h))
    }
    return $true
}
[void][W2]::EnumWindows($cb, [IntPtr]::Zero)
if ($results.Count -eq 0) { "No VALORANT window found" } else { $results }
"SCREEN: " + [System.Windows.SystemParameters]::PrimaryScreenWidth + "x" + [System.Windows.SystemParameters]::PrimaryScreenHeight