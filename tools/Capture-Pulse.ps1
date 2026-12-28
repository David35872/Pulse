param([ValidateSet("overview","active","monitor","rules")][string]$View = "overview")
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class PulseCapture {
    [StructLayout(LayoutKind.Sequential)]
    public struct Rect { public int Left,Top,Right,Bottom; }
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr window,out uint processId);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr window,out Rect bounds);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr window,IntPtr dc,uint flags);
    [DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
}
'@
Write-Host 'Switch to the Pulse window you want to capture within 6 seconds.'
Start-Sleep -Seconds 6
$window = [PulseCapture]::GetForegroundWindow()
[uint32]$ownerId = 0
[void][PulseCapture]::GetWindowThreadProcessId($window,[ref]$ownerId)
if (!$window -or (Get-Process -Id $ownerId).ProcessName -ne 'Pulse') { throw 'Bring Pulse to the foreground. Nothing was saved.' }
$bounds = New-Object PulseCapture+Rect
$context = [IntPtr]::Zero
try { $context = [PulseCapture]::SetThreadDpiAwarenessContext([IntPtr](-4)) } catch {}
try {
    if (![PulseCapture]::GetClientRect($window,[ref]$bounds) -or $bounds.Right -lt 100 -or $bounds.Bottom -lt 50) { throw 'Restore the Pulse window.' }
    $image = New-Object System.Drawing.Bitmap($bounds.Right,$bounds.Bottom,[System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    try {
        $graphics = [Drawing.Graphics]::FromImage($image)
        try {
            $dc = $graphics.GetHdc()
            try { if (![PulseCapture]::PrintWindow($window,$dc,3)) { throw 'Windows could not render the Pulse window.' } }
            finally { $graphics.ReleaseHdc($dc) }
        } finally { $graphics.Dispose() }
        $folder = Join-Path $PSScriptRoot '..\captures'
        [void][IO.Directory]::CreateDirectory($folder)
        $file = Join-Path $folder ("pulse-{0}-{1}.png" -f $View,(Get-Date -Format 'yyyyMMdd-HHmmssfff'))
        $image.Save($file,[Drawing.Imaging.ImageFormat]::Png)
        Write-Host "Saved $file locally. Review visible process names, paths and usernames before sharing."
    } finally { $image.Dispose() }
} finally { if ($context -ne [IntPtr]::Zero) { [void][PulseCapture]::SetThreadDpiAwarenessContext($context) } }
