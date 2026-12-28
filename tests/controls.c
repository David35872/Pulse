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
static D openChild(Target*t,I writing,H*out){
 if(++attempts<3)return 5;
 copy(t->path,L"C:\\child.exe");*out=(H)1;return 0;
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
#include "../src/monitor.h"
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
 return 0;
}
