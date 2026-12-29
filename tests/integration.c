#include "../src/win.h"
#include "../src/core.h"
#include "../src/state.h"
#include "../src/controls.h"
#define PULSE_ENGINE
#include "../src/monitor.h"
#include "../src/game_target.h"
#include "../src/policy.h"
#include "../src/engine.h"
static void notifyGame(Str text){(void)text;}
static I testGaming(Row*r,Target t,H child){
 Managed m={0};m.id=t;defaults(&options);options.optimize=1;
 U now=GetTickCount64();
 reconcile(r,&m,BALANCED_GAME,0,0,now,0,0);
 if(GetPriorityClass(child)!=32)return 10;
 zero(db);seal(&db);zero(m);m.id=t;
 reconcile(r,&m,BALANCED_GAME,0,0,now,0,0);
 if(GetPriorityClass(child)!=32768||!(m.owned&1))return 11;
 reconcile(r,&m,0,0,0,now,0,1);
 if(GetPriorityClass(child)!=32||m.owned)return 12;
 reconcile(r,&m,BALANCED_GAME,0,0,now,0,0);
 if(!SetPriorityClass(child,16384))return 13;
 reconcile(r,&m,0,0,0,now,0,1);
 if(GetPriorityClass(child)!=16384)return 14;
 if(!SetPriorityClass(child,32))return 15;
 zero(m);m.id=t;r->manual=1;
 reconcile(r,&m,BALANCED_GAME,0,0,now,0,0);
 if(GetPriorityClass(child)!=32)return 16;
 r->manual=0;options.balance=1;
 zero(m);m.id=t;
 reconcile(r,&m,0,0,t.pid,now,1,0);
 if(GetPriorityClass(child)!=32)return 17;
 m.applied.value[CPU]=5;m.original.value[CPU]=4;m.owned=m.balanced=1;
 if(!SetPriorityClass(child,16384))return 18;
 r->excluded=1;reconcile(r,&m,0,0,1,now,1,0);
 if(GetPriorityClass(child)!=32||m.balanced)return 19;
 zero(m);m.id=t;r->excluded=0;options.balance=0;
 Str title=L"Detected game";
 reconcile(r,&m,gameMode(&options,0,title),0,0,now,0,0);
 if(GetPriorityClass(child)!=128||m.mode!=PERF_GAME)return 27;
 reconcile(r,&m,0,0,0,now,0,1);
 return GetPriorityClass(child)==32?0:28;
}
static D diagnostic;
static I storageTest(void){
 W local[260];
 if(SHGetFolderPathW(0,28,0,0,local))return 20;
 fmt(folder,L"%ls\\PulseCheck-%u-%llu",local,myPid,GetTickCount64());
 if(!CreateDirectoryW(folder,0))return 20;
 fmt(pending,L"%ls\\test.new",folder);
 loadOptions();draft=options;draft.balance=draft.count=1;
 Profile*p=draft.entries;copy(p->custom.path,exe);p->excluded=1;p->mode=PERF_GAME;
 I rc=21;
 if(saveOptions(0)){
  zero(options);zero(draft);loadOptions();
  p=profile(&options,exe);rc=22;
  if(options.balance&&p&&p->excluded&&p->mode==PERF_GAME){
   draft=options;draft.balance=0;rc=23;
   if(saveOptions(0)&&readOptions(optionsBak,&draft)==1&&draft.balance){
    if(readOptions(optionsPath,&draft)==1&&!draft.balance)rc=0;
   }
  }
 }
 DeleteFileW(optionsPath);DeleteFileW(optionsBak);DeleteFileW(pending);
 if(!RemoveDirectoryW(folder)&&!rc)return 24;
 return rc;
}
static I testChild(void){
 hardware();
 D len=GetModuleFileNameW(0,exe,COUNT(exe));if(!len||len>=COUNT(exe)){diagnostic=GetLastError();return 1;}
 W command[1200];fmt(command,L"\"%ls\" --test-child",exe);
 struct {D size;B space[100];} si={104,{0}};
 struct {H process,thread;D pid,tid;} child={0};
 if(!CreateProcessW(exe,command,0,0,0,0,0,0,&si,&child)){diagnostic=GetLastError();return 2;}
 I result=3;D n=0;H h=0;
 if(snapshot(&n)){
  qsort(scratch,n,sizeof *scratch,pidOrder);
  Row*r=byPid(scratch,n,child.pid);
  if(r&&r->birth){
   Target t={child.pid,r->birth,{0}};
   Row*one[]={r};
   Target game=t;
   W self[PATHLEN];copy(self,exe);
   copy(exe,L"C:\\Pulse\\Pulse.exe");
   I check=verifyGame(&game,one,1,&diagnostic);
   copy(exe,self);
   result=25;
   if(check!=GAME_READY||!samePath(game.path,exe))goto finish;
   result=26;
   if(selectionListed(&game,one,0)||gamePathAllowed(exe)||gamePathAllowed(L"C:\\Games\\antiCheat.exe")||
      gamePathAllowed(L"C:\\Windows\\notepad.exe")||gamePathAllowed(L"C:\\Games\\abc.exe.txt")||
      gamePathAllowed(L"C:\\Games\\..\\hidden.exe")||!gamePathAllowed(L"D:\\My Games\\test.EXE"))goto finish;
   game.birth++;
   if(verifyGame(&game,one,1,&diagnostic)!=GAME_GONE)goto finish;
   game=t;copy(game.path,L"D:\\Different\\Game.exe");
   if(verifyGame(&game,one,1,&diagnostic)!=GAME_GONE)goto finish;
   result=4;
   diagnostic=acquire(&t,0,&h);
   if(!diagnostic){
    CloseHandle(h);h=0;
    Rule rule={0};copy(rule.path,t.path);rule.value[CPU]=5;
    seal(&db);result=5;
    if(update(&db,&rule)){
     inspect(r);result=6;
     if(r->rule==0&&GetPriorityClass(child.process)==16384){
      result=7;t.birth++;
      diagnostic=acquire(&t,1,&h);
      if(diagnostic==1168){
       diagnostic=0;
       t.birth--;result=8;
       if(SetPriorityClass(child.process,32)){
        inspect(r);result=GetPriorityClass(child.process)==32?testGaming(r,t,child.process):9;
       }else diagnostic=GetLastError();
      }
     }
    }
   }
  }
 }
finish:
 if(h)CloseHandle(h);
 CloseHandle(child.thread);WaitForSingleObject(child.process,6000);CloseHandle(child.process);
 return result;
}
#ifdef PULSE_GNU
__attribute__((noinline))
#endif
static I runTest(void){
 I argc=0;W**argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 I child=argv&&argc==2&&!lstrcmpW(argv[1],L"--test-child");
 I ci=argv&&argc==2&&!lstrcmpW(argv[1],L"--ci");if(argv)LocalFree(argv);
 if(child){Sleep(4000);return 0;}
 I code=testChild();if(!code)code=storageTest();if(ci)return code;W message[1024];
 if(code){
  static const Str step[]={L"",L"Read executable path",L"Create child process",L"Read child snapshot",
   L"Verify child identity and permissions",L"Validate rule",L"Apply and read Below Normal",
   L"Reject mismatched creation time",L"Restore Normal",L"Preserve Current setting",
   L"Respect Always",L"Apply Balanced Gaming",L"Restore game priority",L"Set external priority",L"Preserve external priority",L"Reset test child",
   L"Respect manual override",L"Protect foreground",L"Prepare excluded child",L"Restore excluded priority",
   L"Create isolated storage",L"Write automation",L"Reload profile and exclusion",L"Check backup and second save",L"Clean up test folder",L"Verify a selected running game",L"Reject invalid game paths and stale targets",L"Automatic Performance Gaming CPU priority",L"Restore priority after Performance Gaming"};
  W error[96]={0};
  if(diagnostic)fmt(error,L"\nWindows error 0x%08X",diagnostic);
  fmt(message,L"FAIL - step %d: %ls%ls\n%ls\n\nPress Ctrl+C to copy this message.",code,step[code],error,events?status:L"");
 }
 else copy(message,L"PASS - child snapshot, identity, automatic priority, PID reuse guard, Current and Always, gaming, restoration, foreground, exclusions and settings backup.");
 MessageBoxW(0,message,L"Pulse Check",code?48:64);return code;
}
#ifdef _MSC_VER
int main(void){return runTest();}
#else
ENTRY(runTest)
#endif
