#pragma once
static void reveal(Str path){
 if((L)ShellExecuteW(window,L"explore",path,0,0,1)<=32)warn(window,L"Could not open this folder.");
}
static void appFolder(void){
 W dir[PATHLEN];copy(dir,exe);W*p=wcsrchr(dir,L'\\');if(p){p[1]=0;reveal(dir);}
}
static void transferRules(I import){
 W file[512],tmp[512],msg[800];
 fmt(file,L"%ls\\Pulse-export.dat",folder);fmt(tmp,L"%ls\\export-%u-%llu.new",folder,myPid,GetTickCount64());
 if(import){
  if(loadFile(file,&stage)!=1){failed(L"Missing or invalid Pulse-export.dat in the rules folder",13);return;}
  I rt=0;for(D i=0;i<stage.count;i++)if(stage.rule[i].value[CPU]==1)rt=1;
  fmt(msg,L"Replace all Always rules with %u rules from\n%ls?\n\nOnly import your own trusted settings. Review them before restarting target apps.%ls",stage.count,file,rt?L"\nWARNING: Includes Real Time rules that may freeze Windows.":L"");
  if(ask(window,msg)&&commit(0)){syncRules();record(L"Rules imported for future launches.",0);}
 }else{
  fmt(msg,L"Export %u rules to\n%ls?\n\nThis replaces the previous export and includes local paths.",db.count,file);
  if(!ask(window,msg))return;
  if(!writeBytes(tmp,&db,used(&db))||!MoveFileExW(tmp,file,9))failed(L"Export failed",GetLastError());
  else{record(L"Rules exported.",0);reveal(folder);}
 }
}
static void topMenu(I which){
 if(busy||editing)return;
 busy=1;H root=menu();Target game={(D)selected,selBirth,{0}};
 I live=tab<2&&selectionListed(&game,view,count);
 if(which==0){
  item(root,1,L"Hide Pulse",0,!inTray);
  item(root,2,L"Start at sign-in",registered(exe),0);
  item(root,600,L"Create desktop shortcut",0,0);
  divider(root);sub(root,powerMenu(),L"Active Power Profile");
  divider(root);item(root,4,L"Exit Pulse",0,0);
 }else if(which==1){
  item(root,5,L"Import Rules...",0,locked);item(root,6,L"Export Rules...",0,locked);
  divider(root);item(root,7,L"Open rules folder",0,0);item(root,8,L"Open Pulse folder",0,0);
 }else if(which==2){
  item(root,10,L"All Process",tab==0,0);item(root,11,L"Active Process",tab==1,0);
  divider(root);item(root,14,L"Show graph",!collapsed,0);item(root,15,L"Pause graph",frozen,0);
  item(root,49,L"GPU widget",!hideGpu,0);item(root,50,L"Memory widget",!hideMemory,0);
  item(root,19,L"Show Actions Log",!hideLog,0);
  item(root,16,L"Find process...",0,0);
 }else if(which==3){
  addOptions(root,&game);
  H general=menu(),rate=menu();
  item(general,17,L"Windows Startup Apps...",0,0);
  for(I i=0;i<4;i++){W line[32];fmt(line,L"%u ms",intervals[i]);item(rate,20+i,line,speed==i,0);}
  sub(general,rate,L"Refresh interval");sub(root,general,L"General");
  item(root,18,L"Clear session log...",0,!events);
  static const Str groupNames[]={L"CPU",L"GPU",L"Memory",L"I/O"};
  static const I groupOf[]={0,0,3,1,2,0,0,0};
  for(I g=0;g<4;g++){
   H m=menu();
   item(m,0,live?L"Selected process":L"Select a process first",0,1);
   for(I j=0;j<NK;j++)if(groupOf[j]==g)item(m,30+j,kinds[j],0,!live);
   if(g==1)item(m,40,L"Windows Graphics settings...",0,0);
   sub(root,m,groupNames[g]);
  }
  sub(root,powerMenu(),L"Power");divider(root);
  item(root,3,L"Reset all saved rules...",0,locked?0:!db.count);
 }else if(which==4){
  item(root,800,L"Game Library...",0,0);
  item(root,801,L"Performance Overlay",widgets&&pinned,0);divider(root);
  item(root,802,L"PresentMon 2.6.1 and licenses...",0,0);
  item(root,809,L"Live FPS + stutter detection",bench.child&&bench.live,!live||bench.child||updateProcess);
  item(root,803,L"Benchmark selected game - Before",0,!live||bench.child||updateProcess);
  item(root,804,L"Capture After",0,bench.child||updateProcess||bench.tuning||bench.done!=1);
  item(root,805,L"Optimize My Game - AutoTune...",0,!live||bench.child||updateProcess);
  item(root,806,L"Run next AutoTune trial",0,bench.child||updateProcess||!bench.tuning||!bench.done||bench.done>=3);
  item(root,807,L"Cancel capture",0,!bench.child);
  item(root,808,L"Results...",0,!bench.done||bench.child);
  divider(root);item(root,48,L"System Monitor...",widgets!=0,0);
  item(root,41,L"Hardware details...",0,0);item(root,40,L"Graphics settings...",0,0);
  item(root,704,L"Power settings...",0,0);item(root,17,L"Startup Apps...",0,0);
  divider(root);item(root,42,L"Windows Task Manager",0,0);
 }else if(which==5){
  item(root,43,L"What's new in Pulse 11.0.1",0,0);item(root,44,L"Check for updates...",0,bench.child!=0);
  item(root,518,L"Automatic update checks",options.detect&AUTO_UPDATE,0);
  item(root,8,L"Open installed location",0,0);
 }else{
  item(root,45,L"Using Pulse...",0,0);item(root,46,L"Permissions and error codes",0,0);
  divider(root);item(root,47,L"About Pulse",0,0);
 }
 Point pt={px(menuX[which]),px(23)};ClientToScreen(window,&pt);
 I cmd=popupAt(root,pt);
 if(cmd==1){saveLayout();ShowWindow(window,0);}
 else if(cmd==2)changeStartup(!registered(exe));
 else if(cmd>=501&&cmd<=536)optionCommand(cmd,&game);
 else if(cmd==600){
  W desktop[260],path[512];
  if(SHGetFolderPathW(0,16,0,0,desktop))warn(window,L"Could not locate your Desktop.");
  else{
   fmt(path,L"%ls\\Pulse.lnk",desktop);
   if(GetFileAttributesW(path)!=0xffffffffu)warn(window,L"Pulse.lnk already exists on your Desktop. Rename or remove it first.");
   else if(!shortcut(exe,path))warn(window,L"Could not create the Desktop shortcut.");
   else record(L"Desktop shortcut created.",0);
  }
 }
 else if(cmd==4){busy=0;DestroyWindow(window);return;}
 else if(cmd==5||cmd==6)transferRules(cmd==5);
 else if(cmd==7)reveal(folder);
 else if(cmd==8)appFolder();
 else if(cmd==14){collapsed=!collapsed;resize();}
 else if(cmd==15)frozen=!frozen;
 else if(cmd==49)hideGpu=!hideGpu;
 else if(cmd==50)hideMemory=!hideMemory;
 else if(cmd==800)gameLibrary();
 else if(cmd==801){
  openMonitor();
  if(widgets&&SetWindowPos(widgets,(H)(L)(pinned?-2:-1),0,0,0,0,0x13))pinned=!pinned;
 }
 else if(cmd==802){
  if(ask(window,L"PresentMon CLI 2.6.1 x64 by Intel is built into Pulse. No separate installation is required.\n\nOpen the verified component folder to read LICENSE.txt and THIRD_PARTY.txt?")){if(ensureMonitor())reveal(pmDirectory);}
 }
 else if(cmd>=803&&cmd<=806)beginCapture(game,cmd>=805,cmd==804||cmd==806,0);
 else if(cmd==809){
  beginCapture(game,0,0,1);
  if(bench.child&&bench.live){
   openMonitor();if(widgets&&SetWindowPos(widgets,(H)(L)-1,0,0,0,0,0x13))pinned=1;
  }
 }
 else if(cmd==807)cancelCapture();
 else if(cmd==808)showScores();
 else if(cmd==48)openMonitor();
 else if(cmd==19){hideLog=!hideLog;clamp();}
 else if(cmd==17)settingsLink(L"ms-settings:startupapps");
 else if(cmd==18&&ask(window,L"Clear the in-memory activity log?")){events=logSelection=logSeen=0;logScroll=0;zero(history);copy(status,L"Session log cleared.");alarm=0;rebuild();}
 else if(cmd>=20&&cmd<=23){
  if(SetTimer(window,1,intervals[cmd-20],0)){speed=cmd-20;lastTimer=0;uiResponse=-1;}
  else failed(L"Cannot change refresh interval",GetLastError());
 }else if(cmd==40)settingsLink(L"ms-settings:display-advancedgraphics");
 else if(cmd==41)showHardware();
 else if(cmd==42){
  W path[512],sys[260];D n=GetSystemDirectoryW(sys,260);
  if(n&&n<260){fmt(path,L"%ls\\Taskmgr.exe",sys);if((L)ShellExecuteW(window,L"open",path,0,sys,1)<=32)warn(window,L"Could not start Task Manager.");}
 }
 else if(cmd==43)MessageBoxW(window,L"Pulse 11.0.1\n\nPresentMon CLI 2.6.1 is included. Select a running game, then use Tools for Live FPS, Benchmark or AutoTune.",NAME,64);
 else if(cmd==44)checkUpdates();
 else if(cmd==45)MessageBoxW(window,L"Select a process and right-click it, or use Options.\nCurrent changes this instance. Always saves a rule.\n\nCPU Sets: select CPUs, then OK. Clear restores automatic scheduling. Use + for a session preset.\n\nCtrl+F searches. Shift + mouse wheel scrolls columns. Close hides Pulse in the tray.",NAME,64);
 else if(cmd==46)MessageBoxW(window,L"0xC0000061: The required privilege is missing. Windows may deny I/O priority changes even when elevated.\n\n0x00000005: Access denied or blocked by a safety check. Critical and protected targets cannot be changed.",NAME,64);
 else if(cmd==47)MessageBoxW(window,L"Pulse  |  11.0.1  |  Windows x64\nDeveloped by david_k_\n\nFree and open source under the MIT License.\nNo paid upgrades or subscription prompts.",L"About Pulse",64);
 else if(cmd>=700)choosePower(cmd);
 if(cmd==3&&ask(window,L"Delete every saved rule and its backup? This cannot be undone. Running processes and Windows settings will not change.")){
  zero(stage);seal(&stage);
  if(commit(1)){syncRules();record(L"Saved rules cleared.",0);}
 }
 busy=0;
 if(cmd>=10&&cmd<=11)switchTo(cmd-10);
 if(cmd==16){switchTo(0);SetFocus(search);}
 if(cmd>=30&&cmd<30+NK){
  D idx=0;while(idx<count&&((I)view[idx]->pid!=selected||view[idx]->birth!=selBirth))idx++;
  if(idx<count)context(idx,cmd-30);else warn(window,L"Process no longer in the list. Select it again.");
 }
 repaint();
}
