#include <assert.h>
#include "stddef.h"
#include "../src/win.h"
#include "../src/core.h"
#include "../src/state.h"
#include "../src/controls.h"
static D priority=32,io,video,memory,ids[16],idCount;
static U hard;
static I disabled,ignoreWrite,refuse;
static Throttle throttle={1,4,4};
static D mockLast=5;
static I grant,enabled,restores,needPriv;
D GetLastError(void){return mockLast;}
void SetLastError(D d){mockLast=d;}
H GetCurrentProcess(void){return (H)1;}
I LookupPrivilegeValueW(Str a,Str b,H out){return 1;}
I OpenProcessToken(H proc,D access,H*out){*out=(H)2;return 1;}
I AdjustTokenPrivileges(H token,I all,H data,D bytes,H old,D*len){
 if(old){
  if(!grant){mockLast=1300;return 1;}
  *(SinglePrivilege*)old=(SinglePrivilege){1,0,0,0};enabled=1;
 }else{enabled=0;restores++;}
 return 1;
}
I SetPriorityClass(H h,D v){if(refuse)return 0;if(!ignoreWrite)priority=v;return 1;}
D GetPriorityClass(H h){return priority;}
I GetProcessAffinityMask(H h,U*x,U*max){*x=hard;*max=255;return 1;}
I SetProcessAffinityMask(H h,U a){hard=a;return 1;}
I GetProcessPriorityBoost(H h,I*off){*off=disabled;return 1;}
I SetProcessPriorityBoost(H h,I off){disabled=off;return 1;}
static I setIo(H h,D cls,H p,D n){assert(cls==33&&n==4);if(refuse)return (I)0xc0000022u;if(needPriv&&!enabled)return (I)NO_PRIV;io=*(D*)p;return 0;}
static I readIo(H h,D cls,H p,D n,D*ret){assert(cls==33&&n==4);*(D*)p=io;return 0;}
static I setGpu(H h,D v){video=v;return 0;}
static I readGpu(H h,D*v){*v=video;return 0;}
static I info(H h,D cls,H p,D size){
 if(cls==0){assert(size==4);*(D*)p=memory;}
 else{assert(cls==4&&size==12);*(Throttle*)p=throttle;}
 return 1;
}
static I change(H h,D cls,H p,D size){
 if(cls==0)memory=*(D*)p;
 else throttle=*(Throttle*)p;
 return 1;
}
static I selectIds(H h,D*list,D n){
 idCount=n;assert(n<16);
 for(D i=0;i<n;i++)ids[i]=list[i];
 return 1;
}
static I currentIds(H h,D*list,D count,D*n){
 *n=idCount;
 for(D i=0;i<idCount;i++)list[i]=ids[idCount-i-1];
 return 1;
}
static I attempts,calls;
static Str mockPath=L"C:\\child.exe";
D GetDriveTypeW(Str root){return 3;}
D GetFileAttributesW(Str p){return samePath(p,L"D:\\Games\\Frog\\.egstore")?16:0xffffffffu;}
static D openChild(Target*t,I writing,H*out){
 if(++attempts<3)return 5;
 copy(t->path,mockPath);*out=(H)1;return 0;
}
static D handleRule(Target*t,const Rule*r,I only,I manual){calls++;return 0;}
static I warnings;
static void logTest(Str message,I failure){warnings+=failure;}
static I printTest(W*buf,U n,Str format,...){*buf=0;return 0;}
I CloseHandle(H h){return 1;}
I lstrcmpiW(Str a,Str b){return !samePath(a,b);}
W*wcsrchr(Str a,W c){W*last=0;while(*a){if(*a==c)last=(W*)a;a++;}return last;}
W*lstrcpynW(W*d,Str s,I cap){I i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;return d;}
#define acquire openChild
#define applyRule handleRule
#define record logTest
#define eventFor(s,e,p,b) logTest(s,e)
#define _snwprintf printTest
#define PULSE_ENGINE
#include "../src/monitor.h"
#include "../src/policy.h"
#include "../src/engine.h"
static void notifyGame(Str s){}
static Guid activePlan;
static D planWrites,fgTest=20;
static U clockTest=200000;
U GetTickCount64(void){return clockTest;}
H GetForegroundWindow(void){return (H)1;}
D GetWindowThreadProcessId(H h,D*out){*out=fgTest;return 1;}
D PowerGetActiveScheme(H h,Guid**out){*out=&activePlan;return 0;}
H LocalFree(H ptr){return 0;}
D PowerSetActiveScheme(H h,const Guid*g){activePlan=*g;planWrites++;return 0;}
static void testEngine(void){
 zero(db);defaults(&options);options.balance=1;
 Row samples[2]={0};rows=samples;nr=1;
 rows[0].rule=-1;rows[0].pid=15;rows[0].birth=10;rows[0].cpu100=9000;
 copy(rows[0].name,L"child.exe");priority=32;attempts=4;ignoreWrite=0;
 automate(10000,0);automate(14000,0);assert(priority==32);
 automate(15000,0);assert(priority==16384&&balancedCount==1);
 automate(16000,0);assert(priority==16384);
 rows[0].cpu100=50;automate(17000,0);assert(priority==16384);
 automate(20000,0);assert(priority==32&&!balancedCount);
 rows[0].cpu100=9000;automate(30000,0);assert(priority==32);
 automate(50000,0);automate(55000,0);assert(priority==16384);
 fgTest=15;automate(56000,0);assert(priority==32);
 fgTest=20;automate(87000,0);automate(92000,0);assert(priority==16384);
 options.balance=0;automate(93000,0);assert(priority==32);
 options.optimize=options.performancePower=options.count=1;
 Profile*p=options.entries;copy(p->custom.path,L"C:\\child.exe");p->mode=PERF_GAME;
 nr=2;rows[1].pid=16;rows[1].birth=11;copy(rows[1].name,L"child.exe");
 activePlan.a=100;automate(94000,0);assert(gamingCount==2&&planWrites==1&&ownPlan);
 nr=1;automate(95000,0);assert(gamingCount==1&&planWrites==1&&ownPlan);
 nr=0;automate(96000,0);assert(!managed&&!ownPlan&&activePlan.a==100&&planWrites==2);
 defaults(&options);options.optimize=1;
 assert(epicMarker(L"D:\\Games\\Frog\\bin\\x.exe"));
 assert(!epicMarker(L"D:\\Games\\Frogs\\x.exe"));
 mockPath=L"E:\\SteamLibrary\\SteamApps\\Common\\Future\\Bin\\Next.exe";
 zero(samples);nr=1;samples[0].pid=28;samples[0].birth=104;copy(samples[0].name,L"Next.exe");
 automate(97000,0);assert(!gamingCount);
 samples[0].visible=1;automate(98000,0);assert(gamingCount==1);
 samples[0].visible=0;automate(99000,0);assert(gamingCount==1);
 options.detect=1;automate(100000,0);assert(!gamingCount);
 options.detect=3;options.count=1;copy(options.entries[0].custom.path,mockPath);
 options.entries[0].mode=NO_GAME;automate(101000,0);assert(!gamingCount);
 nr=0;automate(102000,0);mockPath=L"C:\\child.exe";
 sharedPlan(1,0);activePlan.a=200;sharedPlan(0,0);
 assert(activePlan.a==200&&planWrites==3&&!ownPlan);
 sharedPlan(1,0);manualPlan();sharedPlan(0,0);assert(planWrites==4&&!ownPlan);
 Managed m={0};m.id.pid=99;m.id.birth=123;Row r={0};r.pid=99;r.birth=123;
 priority=32;memory=3;
 reconcile(&r,&m,BALANCED_GAME,0,20,100000,0,0);
 assert(priority==32768&&memory==5);
 reconcile(&r,&m,gameMode(&options,0,L"Detected game"),0,20,101000,0,0);
 assert(priority==128&&memory==5);
 reconcile(&r,&m,0,0,20,102000,0,1);
 assert(priority==32&&memory==3);
 zero(m);m.id.pid=99;m.id.birth=123;p->custom.value[CPU]=4;
 reconcile(&r,&m,CUSTOM_GAME,p,20,110000,0,0);
 p->custom.value[CPU]=3;reconcile(&r,&m,CUSTOM_GAME,p,20,111000,0,0);
 assert(priority==32768);
 priority=128;reconcile(&r,&m,0,0,20,112000,0,1);
 assert(priority==128);
}
static void advancedTest(void){
 defaults(&options);
 options.detect|=SMART_DEFAULT|QUIET_BACKGROUND|AUTO_UPDATE;
 options.checksum=optionHash(&options);
 assert(validOptions(&options,optionSize(&options)));
 assert(gameMode(&options,0,L"CS2")==SMART_GAME);
 assert(chooseSmart(L"cs2.exe",8,0)==COMP_GAME&&chooseSmart(L"cs2.exe",4,0)==LOW_GAME);
 assert(chooseSmart(L"cs2.exe",8,1)==STREAM_GAME&&chooseSmart(L"abc.exe",8,0)==AAA_GAME);
 assert(broadcast(L"obs64.exe")&&!broadcast(L"game.exe"));
 backgroundSession=1;
 assert(backgroundApp(L"chrome.exe")&&!backgroundApp(L"obs64.exe"));
 backgroundSession=0;assert(!backgroundApp(L"chrome.exe"));
 nsets=ncpu=6;groups=1;
 for(D i=0;i<6;i++){physicalCore[i]=i/2;cores[i].group=0;cores[i].eff=i<4?12:0;}
 Mask x;D hybrid;
 assert(physicalSelection(&x,0,&hybrid)==3&&hybrid&&x.bits[0]==21);
 assert(physicalSelection(&x,1,&hybrid)==2&&hybrid&&x.bits[0]==5);
 cores[4].group=cores[5].group=1;physicalCore[4]=physicalCore[5]=0;
 assert(physicalSelection(&x,0,&hybrid)==3);
 Managed m={0};m.id.pid=99;m.id.birth=123;Row r={0};r.pid=99;r.birth=123;
 priority=32;gpuGet=0;attempts=8;
 reconcile(&r,&m,COMP_GAME,0,20,115000,0,0);
 assert(m.rolledBack==COMP_GAME&&!m.owned&&priority==32);
 reconcile(&r,&m,COMP_GAME,0,20,116000,0,0);
 assert(!m.owned&&priority==32);
 reconcile(&r,&m,LOW_GAME,0,20,117000,0,0);
 assert(!m.rolledBack&&priority==32768);
 reconcile(&r,&m,0,0,20,118000,0,1);
 assert(priority==32);
}
static void retryTest(void){
 Row r={0};r.pid=8;r.birth=42;copy(r.name,L"child.exe");
 db.count=1;copy(db.rule[0].path,L"C:\\child.exe");
 inspect(&r);inspect(&r);assert(!calls&&!r.handled);
 inspect(&r);inspect(&r);assert(calls==1&&r.handled&&attempts==3);
}
int main(void){
 retryTest();
 Row sample={0};sample.pid=warningPid=20;sample.birth=warningBirth=334;
 rows=&sample;nr=1;warningMB=1024;sample.ram=(U)1024*1048576;
 checkWarning();checkWarning();assert(warnings==1);
 sample.ram--;checkWarning();sample.ram++;checkWarning();assert(warnings==2);
 sample.birth++;checkWarning();assert(!warningMB);rows=0;nr=0;
 Rule rule={0};H h=(H)1;
 assert(applySetting(h,NK,&rule)==87);
 D code=0;priority=12345;assert(readSetting(h,CPU,&code,0)==13);priority=32;
 for(I k=0;k<NK;k++)rule.value[k]=1;
 groups=1;ncpu=8;rule.affLayout=8;rule.affinity.bits[0]=0x81;
 assert(applySetting(h,AFF,&rule)==0&&hard==0x81);
 rule.affinity.bits[0]=0x100;
 assert(applySetting(h,AFF,&rule)==87&&hard==0x81);
 rule.affinity.bits[0]=0x81;
 groups=2;assert(applySetting(h,AFF,&rule)==50);
 rule.value[CPU]=5;
 assert(applySetting(h,CPU,&rule)==0&&priority==16384);
 ignoreWrite=1;rule.value[CPU]=2;assert(applySetting(h,CPU,&rule)==13);
 refuse=1;assert(applySetting(h,CPU,&rule)==5);refuse=0;
 assert(applySetting(h,GPU,&rule)==50);
 ntSet=setIo;ntGet=readIo;gpuSet=setGpu;gpuGet=readGpu;
 setInfo=change;getInfo=info;
 for(D i=1;i<=5;i++){
  rule.value[GPU]=i;rule.value[MEM]=i;
  assert(applySetting(h,GPU,&rule)==0&&video==5-i);
  assert(applySetting(h,MEM,&rule)==0&&memory==6-i);
  if(i<=4){rule.value[IO]=i;assert(applySetting(h,IO,&rule)==0&&io==4-i);}
 }
 rule.value[IO]=1;io=0;refuse=1;assert(applySetting(h,IO,&rule)==0xc0000022u);
 refuse=0;needPriv=1;grant=0;assert(applySetting(h,IO,&rule)==NO_PRIV&&!enabled&&io==0);
 grant=1;assert(!applySetting(h,IO,&rule)&&!enabled&&io==3&&restores==1);
 grant=0;assert(!applySetting(h,IO,&rule)&&restores==1);
 assert(applySetting(h,ECO,&rule)==0&&throttle.control==5&&throttle.state==5);
 rule.value[ECO]=2;assert(applySetting(h,ECO,&rule)==0&&throttle.state==4);
 assert(applySetting(h,BOOST,&rule)==0&&!disabled);
 rule.value[BOOST]=2;assert(applySetting(h,BOOST,&rule)==0&&disabled);
 nsets=128;layout=705;getSets=currentIds;setSets=selectIds;
 for(D i=0;i<nsets;i++)cores[i].id=800+i;
 flip(&rule.sets,0);flip(&rule.sets,65);
 assert(applySetting(h,SETS,&rule)==50);
 rule.setLayout=layout;
 assert(applySetting(h,SETS,&rule)==0&&idCount==2&&ids[0]==800&&ids[1]==865);
 zero(rule.sets);assert(applySetting(h,SETS,&rule)==0&&!idCount);
 testEngine();advancedTest();
 return 0;
}
