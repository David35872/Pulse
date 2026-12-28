#pragma once
#define PREFKEY L"Software\\Pulse Process Manager"
#define STARTVALUE L"StartupCommandV7"
static I changeStartup(I enable){
 W cmd[1024];runCommand(cmd,exe);
 if(enable&&lstrlenW(cmd)>=260)return failed(L"Move Pulse to a shorter path to enable startup",206);
 if(!enable&&!registered(exe)){record(L"This copy is not registered at sign-in.",0);return 1;}
 I rc=regWrite(RUNKEY,RUNNAME,enable?cmd:0);
 if(rc||registered(exe)!=enable)return failed(L"Could not verify sign-in registration",rc?rc:13);
 rc=regWrite(PREFKEY,STARTVALUE,enable?cmd:L"Off");
 if(rc)return failed(L"Startup entry changed but could not save your preference",rc);
 record(enable?L"Registered at sign-in. Check Windows Startup Apps for external restrictions.":L"Sign-in registration removed.",0);return 1;
}
static void onboarding(void){
 W previous[1024]={0},current[1024]={0};D bytes=sizeof previous;
 I a=RegGetValueW(HKCU,PREFKEY,STARTVALUE,2,0,previous,&bytes);
 bytes=sizeof current;
 I b=RegGetValueW(HKCU,RUNKEY,RUNNAME,2,0,current,&bytes);
 if((a&&a!=2)||(b&&b!=2)){record(L"Cannot inspect sign-in registration. Check Startup Apps.",1);return;}
 if(!a&&(!lstrcmpW(previous,L"Off")||b==2))return;
 if(registered(exe)){
  if((a||lstrcmpiW(previous,current))&&regWrite(PREFKEY,STARTVALUE,current))
   record(L"Unable to remember the current startup path.",1);
  return;
 }
 if(!b){
  W*end=current[0]==L'"'?wcschr(current+1,L'"'):0;
  if(!end||lstrcmpiW(end,L"\" --tray")||(!a&&lstrcmpiW(previous,current))){
   record(L"Sign-in entry changed externally. Review Main > Start at sign-in.",1);return;
  }
  *end=0;
  if(a&&lstrcmpiW(leaf(current+1),L"Pulse.exe")){record(L"Startup name already in use.",1);return;}
 }
 changeStartup(1);
}
