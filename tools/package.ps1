param([ValidateSet("signed","unsigned")][string]$Mode="unsigned")
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath (Join-Path $PSScriptRoot '..')
$names = @('Pulse.exe','PulseSetup.exe','PulseCheck.exe')
$thumb = $env:PULSE_CERT_SHA1 -replace '\s',''
$hashes = foreach ($name in $names) {
 $path = "dist\$name"
 $v = (Get-Item -LiteralPath $path).VersionInfo
 if ($v.OriginalFilename -ne $name -or $v.FileVersion -ne '10.0.1.0') { throw "Incorrect metadata for $name" }
 if ($Mode -eq 'signed') {
  $sig = Get-AuthenticodeSignature -LiteralPath $path
  if ($sig.Status -ne 'Valid' -or !$sig.TimeStamperCertificate -or $sig.SignerCertificate.Thumbprint -ne $thumb) { throw "Invalid publisher or timestamp for $name" }
 }
 (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() + "  $name"
}
$hashes | Set-Content -Encoding ASCII -Path dist\SHA256SUMS.txt
$hashes[0] | Set-Content -Encoding ASCII -Path SHA256SUMS.txt
$hashes | Set-Content -Encoding ASCII -Path build\SHA256SUMS.txt
Add-Type -AssemblyName System.IO.Compression.FileSystem
$stage = Join-Path $PWD ("build\package-" + [Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path "$stage\dist" | Out-Null
try {
 foreach ($file in (Get-Content tools\package-files.txt)) {
  if ($file -notmatch '^(assets|src|tests|tools)/[a-zA-Z0-9._-]+$' -or $file.EndsWith('/..')) { throw 'Invalid package entry' }
  $target = Join-Path $stage $file
  New-Item -ItemType Directory -Force -Path (Split-Path $target) | Out-Null
  Copy-Item -LiteralPath $file -Destination $target
 }
 foreach ($file in @('Pulse.exe','build.cmd','README.md','TESTARE.md','ERORI.md')) {
  Copy-Item -LiteralPath $file -Destination $stage
 }
 foreach ($file in @('LICENSE','CHANGELOG.md')) {
  $src = if (Test-Path $file) { $file } else { "dist\$file" }
  Copy-Item -LiteralPath $src -Destination "$stage\dist"
 }
 foreach ($file in ($names + 'SHA256SUMS.txt')) {
  Copy-Item -LiteralPath "dist\$file" -Destination "$stage\dist"
 }
 $zip = Join-Path $PWD 'Pulse-10.0.1-x64.zip'
 [IO.Compression.ZipFile]::CreateFromDirectory($stage,"$stage.zip")
 Move-Item -LiteralPath "$stage.zip" -Destination $zip -Force
} finally {
 Remove-Item -LiteralPath $stage -Recurse -Force
}
