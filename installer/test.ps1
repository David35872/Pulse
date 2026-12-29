$ErrorActionPreference = 'Stop'
if ($env:GITHUB_ACTIONS -ne 'true') {throw 'This test requires a disposable runner'}
$dir = Join-Path $env:RUNNER_TEMP 'Pulse Test'
$setup = "$pwd\dist\PulseSetup-Wizard.exe"
$desktop = Join-Path ([Environment]::GetFolderPath('DesktopDirectory')) 'Pulse.lnk'
$start = Join-Path ([Environment]::GetFolderPath('Programs')) 'Pulse.lnk'
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$uninstall = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\Pulse.ProcessManager.david_k__is1'
foreach ($mode in 'default','off') {
 $params = '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /DIR="' + $dir + '"'
 if ($mode -eq 'off') {$params += ' /TASKS="!desktopicon,!startup,!startupoff"'}
 $p = Start-Process $setup $params -Wait -PassThru
 if ($p.ExitCode -ne 0) {throw "Installation failed $($p.ExitCode)"}
 if ((Get-FileHash "$dir\Pulse.exe").Hash -ne (Get-FileHash .\Pulse.exe).Hash) {throw 'Installed EXE mismatch'}
 if (!(Test-Path $uninstall) -or !(Test-Path $start)) {throw 'Missing Windows app or Start menu entry'}
 $entry = (Get-ItemProperty $run -ErrorAction SilentlyContinue).'Pulse Process Manager'
 if ($mode -eq 'default') {
  if ($entry -ne ('"' + $dir + '\Pulse.exe" --tray')) {throw "Startup mismatch $entry"}
  $link = (New-Object -ComObject WScript.Shell).CreateShortcut($desktop)
  if ($link.TargetPath -ne "$dir\Pulse.exe") {throw 'Wrong desktop shortcut'}
 } elseif ($entry -or (Test-Path $desktop)) {throw 'Opt-out ignored'}
 $p = Start-Process "$dir\unins000.exe" '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' -Wait -PassThru
 if ($p.ExitCode -ne 0 -or (Test-Path $start) -or (Test-Path $desktop) -or (Test-Path $uninstall) -or (Test-Path "$dir\Pulse.exe") -or (Get-ItemProperty $run -ErrorAction SilentlyContinue).'Pulse Process Manager') {throw 'Uninstall failed'}
 "PASS $mode - install, shortcuts, startup, removal"
}
