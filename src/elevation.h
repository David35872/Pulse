#pragma once
static I requestAdmin(I trayStart,I alreadyRequested){
 D type=0;
 if(alreadyRequested||!tokenInfo(GetCurrentProcess(),18,&type,sizeof type)||type!=3)return 0;
 ShellRun run={0};run.size=sizeof run;run.mask=0x100|0x400;
 run.verb=L"runas";run.file=exe;run.show=1;
 run.params=trayStart?L"--tray --admin-requested":L"--admin-requested";
 I com=CoInitializeEx(0,6);
 I launched=ShellExecuteExW(&run);
 D code=launched?0:last();
 if(com>=0)CoUninitialize();
 if(!launched){
  W line[160];
  fmt(line,L"Administrator request %ls [0x%08X]. Continuing with standard permissions.",code==1223?L"cancelled":L"failed",code);
  record(line,1);
 }
 return launched;
}
