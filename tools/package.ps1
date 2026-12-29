param([ValidateSet("signed","unsigned")][string]$Mode="unsigned")
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath (Join-Path $PSScriptRoot '..')
$names = @('Pulse.exe','PulseSetup.exe','PulseCheck.exe')
$public = $names
$thumb = $env:PULSE_CERT_SHA1 -replace '\s',''
$hashes = foreach ($name in $names) {
 $path = "dist\$name"
 $v = (Get-Item -LiteralPath $path).VersionInfo
 if ($v.OriginalFilename -ne $name -or $v.FileVersion -ne '10.0.0.0') { throw "Incorrect metadata for $name" }
 if ($Mode -eq 'signed') {
  $sig = Get-AuthenticodeSignature -LiteralPath $path
  if ($sig.Status -ne 'Valid' -or !$sig.TimeStamperCertificate -or $sig.SignerCertificate.Thumbprint -ne $thumb) { throw "Invalid publisher or timestamp for $name" }
 }
 (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() + "  $name"
}
$hashes | Set-Content -Encoding ASCII -Path dist\SHA256SUMS.txt
$hashes[0] | Set-Content -Encoding ASCII -Path SHA256SUMS.txt
$hashes | Set-Content -Encoding ASCII -Path build\SHA256SUMS.txt
$items = @($public | ForEach-Object { "dist\$_" }) + @('build\SHA256SUMS.txt')
Compress-Archive -LiteralPath $items -DestinationPath "Pulse-10.0.0-x64.zip" -Force
