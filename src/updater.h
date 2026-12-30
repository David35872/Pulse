static const W updateScript[]=
 L"$ErrorActionPreference='Stop'\r\n"
 L"$ProgressPreference='SilentlyContinue'\r\n"
 L"$env:PSModulePath=$PSHOME+'\\Modules'\r\n"
 L"Add-Type -AssemblyName System.Windows.Forms\r\n"
 L"function notice($text){if($quiet){return};[void][System.Windows.Forms.MessageBox]::Show($text,'Pulse Updates')}\r\n"
 L"$tmp=$null\r\n"
 L"try {\r\n"
 L" $ev=[Threading.EventWaitHandle]::OpenExisting($eventName)\r\n"
 L" $app=Get-Process -Id $pulseId\r\n"
 L" $dest=$app.MainModule.FileName\r\n"
 L" $dir=[IO.Path]::GetDirectoryName($dest)\r\n"
 L" $current=[Diagnostics.FileVersionInfo]::GetVersionInfo($dest)\r\n"
 L" [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12\r\n"
 L" $headers=@{'User-Agent'='Pulse-Updater';Accept='application/vnd.github+json'}\r\n"
 L" $r=Invoke-RestMethod -UseBasicParsing -Uri 'https://api.github.com/repos/David35872/Pulse/releases/latest' -Headers $headers -TimeoutSec 20\r\n"
 L" if($r.draft -or $r.prerelease -or $r.tag_name -cnotmatch '^v[0-9]+\\.[0-9]+\\.[0-9]+$'){throw 'Invalid stable release.'}\r\n"
 L" $v=[version]$r.tag_name.Substring(1)\r\n"
 L" $target=[version]::new($v.Major,$v.Minor,$v.Build,0)\r\n"
 L" if($target -le [version]$current.FileVersion){notice ('No newer stable release. Running Pulse '+$current.FileVersion);exit 0}\r\n"
 L" $files=@($r.assets | Where-Object {$_.name -ceq 'Pulse.exe'})\r\n"
 L" $file=$files[0]\r\n"
 L" if($files.Count -ne 1 -or $file.size -lt 1024 -or $file.size -gt 134217728 -or $file.digest -notmatch '^sha256:[0-9a-f]{64}$'){throw 'Release needs a standalone Pulse.exe and a GitHub SHA-256 digest.'}\r\n"
 L" $hash=$file.digest.Substring(7)\r\n"
 L" $question='Install Pulse '+$v+' from David35872/Pulse on GitHub? This replaces only '+$dest+', keeps a .bak copy and restarts Pulse. The download may be unsigned.'\r\n"
 L" if([System.Windows.Forms.MessageBox]::Show($question,'Pulse Updates','YesNo','Question','Button2') -ne 'Yes'){exit 2}\r\n"
 L" $quiet=0\r\n"
 L" $base=[IO.Path]::Combine($dir,'Pulse-'+[guid]::NewGuid().ToString('N'))\r\n"
 L" $tmp=$base+'.exe'\r\n"
 L" $bak=$base+'.bak'\r\n"
 L" $url='https://github.com/David35872/Pulse/releases/download/'+$r.tag_name+'/Pulse.exe'\r\n"
 L" Invoke-WebRequest -UseBasicParsing -Uri $url -Headers $headers -TimeoutSec 90 -OutFile $tmp\r\n"
 L" function verifyFile($path){\r\n"
 L"  if((Get-Item -LiteralPath $path).Length -ne $file.size -or (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $hash){throw 'Size or SHA-256 mismatch.'}\r\n"
 L"  $info=[Diagnostics.FileVersionInfo]::GetVersionInfo($path)\r\n"
 L"  if($info.ProductName -ne 'Pulse' -or $info.OriginalFilename -ne 'Pulse.exe' -or [version]$info.FileVersion -ne $target){throw 'Wrong executable or version.'}\r\n"
 L" }\r\n"
 L" verifyFile $tmp\r\n"
 L" $old=Get-AuthenticodeSignature -LiteralPath $dest\r\n"
 L" $new=Get-AuthenticodeSignature -LiteralPath $tmp\r\n"
 L" if($new.Status -notin @('Valid','NotSigned') -or ($old.SignerCertificate -and ($new.Status -ne 'Valid' -or $old.SignerCertificate.Subject -ne $new.SignerCertificate.Subject))){throw 'Publisher verification failed.'}\r\n"
 L" if($app.HasExited){throw 'Pulse already exited. Please retry.'}\r\n"
 L" [void]$ev.Set()\r\n"
 L" if(!$app.WaitForExit(30000)){throw 'Pulse is still running. Update cancelled.'}\r\n"
 L" [IO.File]::Replace($tmp,$dest,$bak)\r\n"
 L" try {\r\n"
 L"  $lock=[IO.File]::OpenRead($dest)\r\n"
 L"  try {\r\n"
 L"   verifyFile $dest\r\n"
 L"   $launched=Start-Process -FilePath $dest -WorkingDirectory $dir -PassThru\r\n"
 L"  } finally {$lock.Dispose()}\r\n"
 L" } catch {\r\n"
 L"  [IO.File]::Replace($bak,$dest,$tmp)\r\n"
 L"  throw 'Launch failed. Previous version restored. Reopen Pulse.'\r\n"
 L" }\r\n"
 L"} catch {\r\n"
 L" notice ('Update failed. '+$_.Exception.Message)\r\n"
 L" exit 1\r\n"
 L"} finally {\r\n"
 L" if($tmp -and [IO.File]::Exists($tmp)){[IO.File]::Delete($tmp)}\r\n"
 L"}\r\n";
static H updateProcess,updateReady;
static void startCheck(I quiet){
 if(updateProcess){warn(window,L"An update check is already running.");return;}
 W sys[260],ps[400],eventName[120];static W command[12000];
 struct {D cb;B rest[100];} si={104,{0}};
 struct {H process,thread;D pid,tid;} pi={0};
 D len=GetSystemDirectoryW(sys,COUNT(sys));
 if(!len||len>=COUNT(sys)){warn(window,L"Cannot locate Windows PowerShell.");return;}
 fmt(ps,L"%ls\\WindowsPowerShell\\v1.0\\powershell.exe",sys);
 fmt(eventName,L"Local\\Pulse.Update.%u.%llu",myPid,GetTickCount64());
 fmt(command,L"\"%ls\" -NoLogo -NoProfile -NonInteractive -STA -Command \"$quiet=%u; $pulseId=%u; $eventName='%ls'; %ls\"",ps,(D)quiet,myPid,eventName,updateScript);
 SetLastError(0);
 updateReady=CreateEventW(0,1,0,eventName);
 if(!updateReady||GetLastError()==183||!CreateProcessW(ps,command,0,0,0,0x08000000,0,sys,&si,&pi)){
  if(updateReady)CloseHandle(updateReady);
  updateReady=0;warn(window,L"Cannot start the updater. Check Windows PowerShell availability.");return;
 }
 CloseHandle(pi.thread);updateProcess=pi.process;
 record(L"Checking GitHub Releases for updates...",0);
}
static void checkUpdates(void){startCheck(0);}
static I updateTick(void){
 if(!updateProcess)return 0;
 if(!WaitForSingleObject(updateProcess,0)){
  D code=1;GetExitCodeProcess(updateProcess,&code);
  CloseHandle(updateProcess);CloseHandle(updateReady);updateReady=updateProcess=0;
  record(code==0?L"No newer stable release.":code==2?L"Update cancelled.":L"Update failed. Check PowerShell, network and release assets.",code!=0&&code!=2);
 }else if(!busy&&!painting&&!editing&&!WaitForSingleObject(updateReady,0)){
  DestroyWindow(window);return 1;
 }
 return 0;
}
