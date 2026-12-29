$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
if ((Get-FileHash Pulse.exe).Hash -ne (Get-Content SHA256SUMS.txt).Split(' ')[0]) { throw 'Check Pulse.exe against the release checksum' }
$compiler = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Inno Setup 6\ISCC.exe'
if (!(Test-Path $compiler)) { $compiler = (Get-Command ISCC.exe).Source }
New-Item -ItemType Directory -Force build,dist | Out-Null
Add-Type -AssemblyName System.Drawing
$icon = [Drawing.Icon]::new("$pwd\assets\pulse.ico",256,256)
foreach ($width in 328,110) {
 $large = $width -eq 328
 $h = if ($large) {628} else {110}
 $side = if ($large) {184} else {94}
 $name = if ($large) {'side'} else {'mark'}
 $bmp = [Drawing.Bitmap]::new($width,$h,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
 $g = [Drawing.Graphics]::FromImage($bmp)
 $g.Clear([Drawing.Color]::FromArgb(25,25,25))
 $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
 $g.DrawImage($icon.ToBitmap(),[Drawing.Rectangle]::new(($width-$side)/2,($h-$side)/2,$side,$side))
 $bmp.Save("$pwd\build\$name.bmp",[Drawing.Imaging.ImageFormat]::Bmp)
 $g.Dispose(); $bmp.Dispose()
}
$icon.Dispose()
& $compiler installer\Pulse.iss
if ($LASTEXITCODE) {throw 'ISCC failed'}
