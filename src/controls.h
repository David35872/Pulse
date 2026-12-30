#pragma once
#include "catalog.h"
static I (*getInfo)(H,D,H,D),(*setInfo)(H,D,H,D);
static I (*getSets)(H,D*,D,D*),(*setSets)(H,D*,D),(*getLayout)(H,D,D*,H,D);
static I (*ntSet)(H,D,H,D),(*ntGet)(H,D,H,D,D*),(*ntList)(D,H,D,D*);
static I (*gpuSet)(H,D),(*gpuGet)(H,D*);
static D (*readAC)(Guid*),(*writeAC)(const Guid*),(*readDC)(Guid*),(*writeDC)(const Guid*);
#define PROC(var,module,name) var=(void*)GetProcAddress(module,#name)
typedef struct {D id;S group;B index,eff;} Core;
static B physicalCore[MAXCPU];
static Core cores[MAXCPU];
static D ncpu,nsets,layout;
static S groups;
static W cpuName[256]=L"Processor",adapter[256]=L"Display adapter unavailable";
static B ownUser[512];
static I tokenInfo(H h,D kind,H dest,D size){
 H token;D got;if(!OpenProcessToken(h,8,&token))return 0;
 I ok=GetTokenInformation(token,kind,dest,size,&got);CloseHandle(token);return ok;
}
static void hardware(void){
 H k=GetModuleHandleW(L"kernel32.dll"),nt=GetModuleHandleW(L"ntdll.dll"),g=GetModuleHandleW(L"gdi32.dll"),p=GetModuleHandleW(L"powrprof.dll");
 PROC(getInfo,k,GetProcessInformation);PROC(setInfo,k,SetProcessInformation);
 PROC(getSets,k,GetProcessDefaultCpuSets);PROC(setSets,k,SetProcessDefaultCpuSets);
 PROC(getLayout,k,GetSystemCpuSetInformation);
 PROC(ntSet,nt,NtSetInformationProcess);PROC(ntGet,nt,NtQueryInformationProcess);PROC(ntList,nt,NtQuerySystemInformation);
 PROC(gpuSet,g,D3DKMTSetProcessSchedulingPriorityClass);PROC(gpuGet,g,D3DKMTGetProcessSchedulingPriorityClass);
 PROC(readAC,p,PowerGetUserConfiguredACPowerMode);PROC(writeAC,p,PowerSetUserConfiguredACPowerMode);
 PROC(readDC,p,PowerGetUserConfiguredDCPowerMode);PROC(writeDC,p,PowerSetUserConfiguredDCPowerMode);
 myPid=GetCurrentProcessId();ProcessIdToSessionId(myPid,&mySession);
 tokenInfo(GetCurrentProcess(),1,ownUser,sizeof ownUser);tokenInfo(GetCurrentProcess(),20,&elevated,4);
 ncpu=GetActiveProcessorCount(0xffff);groups=GetActiveProcessorGroupCount();
 D len=sizeof(cpuName);RegGetValueW(HKLM,L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",L"ProcessorNameString",2,0,cpuName,&len);
 Display d={0};d.size=sizeof d;
 for(D i=0;EnumDisplayDevicesW(0,i,&d,0);i++)if(d.d.flags&4){copy(adapter,d.d.label);break;}
 if(!getLayout||ncpu>MAXCPU)return;
 len=0;getLayout(0,0,&len,0,0);
 if(!len||len>16*1024*1024)return;
 B *buf=calloc(1,len);D ret=0;
 if(buf&&getLayout(buf,len,&ret,0,0)&&ret<=len){
  for(D i=0;i+20<=ret;){
   D *v=(D*)(buf+i);D size=v[0];if(size<20||size>ret-i)break;
   if(v[1]==0&&nsets<MAXCPU){
    Core c={v[2],(S)v[3],buf[i+14],buf[i+18]};
    D j=nsets++;
    while(j&&(cores[j-1].group>c.group||(cores[j-1].group==c.group&&cores[j-1].index>c.index))){
     cores[j]=cores[j-1];physicalCore[j]=physicalCore[j-1];j--;
    }
    cores[j]=c;physicalCore[j]=buf[i+15];
   }
   i+=size;
  }
 }
 free(buf);
 if(nsets!=ncpu)nsets=0;
 Core stable[MAXCPU];
 for(D i=0;i<nsets;i++){stable[i]=cores[i];stable[i].id=0;}
 layout=hashBytes(stable,nsets*sizeof(Core))^ncpu;
}
typedef struct {D pid;U birth;W path[PATHLEN];} Target;
static I blockedName(Str name){
 static const Str deny[]={L"csrss.exe",L"wininit.exe",L"winlogon.exe",L"smss.exe",L"services.exe",L"lsass.exe",L"svchost.exe",L"dwm.exe",L"fontdrvhost.exe",L"sihost.exe",L"registry",L"system",L"secure system",L"memory compression",L"audiodg.exe",L"msmpeng.exe",L"lsaiso.exe",L"ntoskrnl.exe"};
 for(D i=0;i<COUNT(deny);i++)if(!lstrcmpiW(name,deny[i]))return 1;
 return 0;
}
static D acquire(Target*t,I write,H*out){
 D session=0,n=PATHLEN;W path[PATHLEN];U birth,x,y,z;I critical=1;B user[512];
 if(t->pid<=4||t->pid==myPid||!t->birth||!mySession||
    !ProcessIdToSessionId(t->pid,&session)||session!=mySession)return 5;
 H h=OpenProcess(write?0x1600:0x1000,0,t->pid);
 if(!h&&write&&GetLastError()==5)h=OpenProcess(0x1200,0,t->pid);
 if(!h)return GetLastError();
 D err=5,protection=0;
 if(!GetProcessTimes(h,&birth,&x,&y,&z)||birth!=t->birth){err=1168;goto reject;}
 if(!QueryFullProcessImageNameW(h,0,path,&n)||!n||n>=PATHLEN){err=GetLastError();if(!err)err=5;goto reject;}
 if(t->path[0]&&!samePath(t->path,path)){err=1168;goto reject;}
 if((write&&excludedBinary(path))||blockedName(leaf(path))||!IsProcessCritical(h,&critical)||critical||
  !tokenInfo(h,1,user,sizeof user)||!*(H*)ownUser||!EqualSid(*(H*)ownUser,*(H*)user))goto reject;
 if(getInfo){
  I queried=getInfo(h,7,&protection,4);
  if((queried&&protection!=0xfffffffeu)||(!queried&&write))goto reject;
 }else if(write)goto reject;
 copy(t->path,path);*out=h;return 0;
reject:CloseHandle(h);return err;
}
static const D priorities[]={0,256,128,32768,32,16384,64};
typedef struct {D version,control,state;} Throttle;
static D last(void){D err=GetLastError();return err?err:31;}
static D readSetting(H h,D kind,D*value,Mask*bits){
 D x=0,count=0,ids[MAXCPU];I rc=0,off;U mask,available;Throttle th={1,0,0};
 *value=0;
 switch(kind){
 case CPU:
  x=GetPriorityClass(h);if(!x)return last();
  for(D i=1;i<COUNT(priorities);i++)if(x==priorities[i])*value=i;
  if(!*value)return 13;
  break;
 case AFF:
  if(groups!=1||ncpu>64)return 50;
  if(!GetProcessAffinityMask(h,&mask,&available))return last();
  zero(*bits);bits->bits[0]=mask;*value=1;break;
 case IO:
  if(!ntGet)return 50;
  rc=ntGet(h,33,&x,4,0);if(rc)return (D)rc;if(x>3)return 13;
  *value=4-x;break;
 case GPU:
  if(!gpuGet)return 50;
  rc=gpuGet(h,&x);if(rc)return (D)rc;if(x>4)return 13;
  *value=5-x;break;
 case MEM:
  if(!getInfo)return 50;
  if(!getInfo(h,0,&x,4))return last();
  if(!x||x>5)return 13;
  *value=6-x;break;
 case ECO:
  if(!getInfo)return 50;
  if(!getInfo(h,4,&th,sizeof th))return last();
  *value=(th.control&1)?((th.state&1)?1:2):0;break;
 case SETS:
  if(!getSets||!nsets)return 50;
  if(!getSets(h,ids,MAXCPU,&count))return last();
  if(count>MAXCPU||count>nsets)return 13;
  zero(*bits);
  for(D i=0;i<count;i++)for(D j=0;j<nsets;j++)if(ids[i]==cores[j].id){flip(bits,j);break;}
  if(total(bits)!=count)return 13;
  *value=1;break;
 case BOOST:
  if(!GetProcessPriorityBoost(h,&off))return last();
  *value=off?2:1;break;
 default:return 87;
 }
 return 0;
}
#include "io.h"
static D applySetting(H h,D kind,const Rule*r){
 if(kind>=NK)return 87;
 D v=r->value[kind],ids[MAXCPU],n=0,x=0;I ok=0,rc;Mask check;Throttle th={1,0,0};
 if(!v||v>levels[kind])return 87;
 switch(kind){
 case CPU:ok=SetPriorityClass(h,priorities[v]);break;
 case AFF:
  if(groups!=1||ncpu>64||r->affLayout!=ncpu)return 50;
  if(!validAffinity(&r->affinity,ncpu))return 87;
  ok=SetProcessAffinityMask(h,r->affinity.bits[0]);break;
 case IO:
  if(!ntSet||!ntGet)return 50;
  x=4-v;
  D ioResult=setIoPriority(h,x);if(ioResult)return ioResult;
  ok=1;break;
 case GPU:
  if(!gpuSet||!gpuGet)return 50;
  rc=gpuSet(h,5-v);if(rc)return (D)rc;
  ok=1;break;
 case MEM:
  if(!setInfo||!getInfo)return 50;
  x=6-v;ok=setInfo(h,0,&x,4);break;
 case ECO:
  if(!setInfo||!getInfo)return 50;
  if(!getInfo(h,4,&th,sizeof th))return last();
  th.control|=1;th.state=(th.state&~1u)|(v==1);
  ok=setInfo(h,4,&th,sizeof th);break;
 case SETS:
  if(!getSets||!setSets||!nsets||layout!=r->setLayout)return 50;
  for(D j=0;j<nsets;j++)if(has(&r->sets,j))ids[n++]=cores[j].id;
  if(total(&r->sets)!=n)return 87;
  ok=setSets(h,n?ids:0,n);break;
 case BOOST:ok=SetProcessPriorityBoost(h,v==2);break;
 }
 if(!ok)return last();
 D err=readSetting(h,kind,&x,&check);
 if(err)return err;
 if(x!=v||(kind==AFF&&memcmp(&check,&r->affinity,sizeof check))||
    (kind==SETS&&memcmp(&check,&r->sets,sizeof check)))return 13;
 return 0;
}
#include "retry.h"
static D applyRule(Target*t,const Rule*r,I only,I manual){
 H h;W msg[512];D err=acquire(t,1,&h),result=err;
 if(err){
  fmt(msg,L"PID %u  -  Access denied, protected or no longer the same process",t->pid);
  if(manual)failed(msg,err);
  else{W line[512];fmt(line,L"%.420ls  [0x%08X]",msg,err);eventFor(line,1,t->pid,t->birth);}
  return err;
 }
 for(I i=0;i<NK;i++)if((only<0||i==only)&&r->value[i]){
  err=applySetting(h,i,r);
  if(manual&&i==IO&&err==NO_PRIV&&!elevated){
   err=retryIO(t,h,r->value[i]);
  }
  if(err){
   result=err;
   fmt(msg,L"%.100ls (%u)   %ls not verified  [0x%08X]",leaf(t->path),t->pid,kinds[i],err);
   if(err==NO_PRIV)fmt(msg,L"%.100ls (%u)   %ls: Windows privilege unavailable [0xC0000061]. %ls",leaf(t->path),t->pid,kinds[i],elevated?L"System policy may restrict this level.":L"Retry using Current or run Pulse as administrator.");
   if(err==1223)fmt(msg,L"%.100ls (%u)   I/O priority retry cancelled.",leaf(t->path),t->pid);
   if(manual&&err!=1223)warn(window,msg);
   eventFor(msg,1,t->pid,t->birth);
  }else{
   fmt(msg,L"%.100ls (%u)   %ls   /   %ls   -   verified",leaf(t->path),t->pid,kinds[i],labels[i][r->value[i]-1]);eventFor(msg,0,t->pid,t->birth);
  }
 }
 CloseHandle(h);return result;
}
