#pragma once
typedef struct {Str name;D status;double value;} CounterValue;
static H query,counter,thermal;
static I zoneC=-1;
static I (*collect)(H),(*arrayValues)(H,D,D*,D*,CounterValue*);
static void initGPU(void){
 static I tried;if(tried)return;tried=1;
 H mod=LoadLibraryExW(L"pdh.dll",0,0x800);
 if(!mod)return;
 I (*openQuery)(Str,U,H*),(*addCounter)(H,Str,U,H*);
 PROC(openQuery,mod,PdhOpenQueryW);PROC(addCounter,mod,PdhAddEnglishCounterW);
 PROC(collect,mod,PdhCollectQueryData);PROC(arrayValues,mod,PdhGetFormattedCounterArrayW);
 if(openQuery&&addCounter&&collect&&arrayValues&&!openQuery(0,0,&query)){
  if(addCounter(query,L"\\Thermal Zone Information(*)\\Temperature",0,&thermal))thermal=0;
  if(addCounter(query,L"\\GPU Engine(*)\\Utilization Percentage",0,&counter))counter=0;
 }
}
static I gpuSample(void){
 initGPU();
 for(D i=0;i<nr;i++)rows[i].gpu=-1;
 zoneC=-1;
 if(!query||collect(query))return -1;
 if(thermal){
  D bytes=0,num=0;arrayValues(thermal,0x8200,&bytes,&num,0);
  if(bytes&&bytes<1048576){
   CounterValue*z=calloc(1,bytes);
   if(z&&!arrayValues(thermal,0x8200,&bytes,&num,z)){
    for(D i=0;i<num;i++)if(z[i].status<=1&&z[i].value>=273&&z[i].value<430){
     I c=(I)(z[i].value+0.35)-273;if(c>zoneC)zoneC=c;
    }
   }
   free(z);
  }
 }
 if(!counter)return -1;
 D size=0,n=0;
 arrayValues(counter,0x200,&size,&n,0);
 if(!size||size>16777216)return -1;
 CounterValue*items=calloc(1,size);if(!items)return -1;
 I peak=-1;
 if(!arrayValues(counter,0x200,&size,&n,items)){
  for(D i=0;i<n;i++){
   Str p=items[i].name;double v=items[i].value;
   if(!p||items[i].status>1||!(v>=0&&v<=100)||wcsstr(p,L"pid_")!=p)continue;
   D pid=0;p+=4;
   while(*p>=L'0'&&*p<=L'9')pid=pid*10+(*p++-L'0');
   Row*r=byPid(rows,nr,pid);I pct=(I)(v*10+0.5);
   if(r&&pct>r->gpu)r->gpu=pct;
   if(pct>peak)peak=pct;
  }
 }
 free(items);return peak;
}
#include "history.h"
static void captureLeader(Sample*s){
 Row*r=activeLeader(rows,nr);if(!r)return;
 s->pid=r->pid;s->topHundredths=r->cpu100;copy(s->name,r->name);
 static U born;static D pid;static W account[96];
 if(pid==r->pid&&born==r->birth){copy(s->user,account);return;}
 H h=OpenProcess(0x1000,0,r->pid);if(!h)return;
 U user[64],start,a,b,c;D n=96,dl=128,use;W domain[128];
 if(GetProcessTimes(h,&start,&a,&b,&c)&&start==r->birth&&tokenInfo(h,1,user,sizeof user)&&
    LookupAccountSidW(0,(H)user[0],s->user,&n,domain,&dl,&use)){
  pid=r->pid;born=start;copy(account,s->user);
 }else s->user[0]=0;
 CloseHandle(h);
}
static D threadCount;
static U physicalMB;
static void sampleMetrics(void){
 static U idle,kernel,user,when;static D prevEvents;
 U now=GetTickCount64();if(when&&now-when<600){for(D i=0;i<nr;i++)rows[i].gpu=-1;return;}
 when=now;
 Sample cur={0};cur.cpu=cur.ram=-1;cur.gpu=gpuSample();cur.marker=events!=prevEvents;cur.resp=uiResponse;
 U a,b,c;
 if(GetSystemTimes(&a,&b,&c)){
  U delta=b+c-kernel-user;
  if(kernel&&delta&&a>=idle&&a-idle<=delta)cur.cpu=(I)((delta-(a-idle))*1000/delta);
  idle=a;kernel=b;user=c;
 }
 struct {D size,load;U total,rest[6];} mem={0};mem.size=sizeof mem;
 if(GlobalMemoryStatusEx(&mem)){cur.ram=mem.load*10;physicalMB=mem.total/1048576;}
 threadCount=0;for(D i=0;i<nr;i++)threadCount+=rows[i].threads;
 if(graphPaused())return;
 prevEvents=events;GetLocalTime(&cur.time);captureLeader(&cur);rememberSample(&cur);
}
