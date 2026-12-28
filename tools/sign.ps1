param([Parameter(Mandatory)][ValidateSet("Pulse.exe","PulseSetup.exe","PulseCheck.exe")][string]$Name)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath (Join-Path $PSScriptRoot '..')
$thumb = $env:PULSE_CERT_SHA1 -replace '\s',''
if ($thumb -notmatch '^[a-fA-F0-9]{40}$') { throw 'Set PULSE_CERT_SHA1 to your public certificate thumbprint.' }
$cert = Get-ChildItem -Path Cert:\CurrentUser\My -CodeSigningCert | Where-Object { $_.Thumbprint -eq $thumb }
if (!$cert -or !$cert.HasPrivateKey -or $cert.NotAfter -le (Get-Date) -or $cert.NotBefore -gt (Get-Date)) { throw 'No valid code signing key available.' }
$sdk = $env:WindowsSdkVerBinPath
if (!$sdk) { $sdk = Join-Path $env:WindowsSdkDir "bin\$env:WindowsSDKVersion" }
$tool = Join-Path $sdk 'x64\signtool.exe'
if (!(Test-Path -LiteralPath $tool -PathType Leaf)) { throw 'Install Windows SDK Signing Tools.' }
$path = Join-Path (Get-Location) "dist\$Name"
& $tool sign /s My /sha1 $thumb /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /v $path
if ($LASTEXITCODE -ne 0) { throw 'Signing failed or raised warnings.' }
& $tool verify /pa /all /tw /v $path
if ($LASTEXITCODE -ne 0) { throw 'Verification failed or raised warnings.' }
