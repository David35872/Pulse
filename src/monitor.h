#pragma once
typedef struct {
 D next,threads;U privateBytes;D hardFaults,peakThreads;U cycles,birth,user,kernel;
 S len,max;W *name;I base;U pid,parent;D handles,session;U key,peakVM,vm;D faults;U peakWorking,working;
} NativeRow;
_Static_assert(offsetof(NativeRow,working)==144&&offsetof(NativeRow,pid)==80,"snapshot layout");
typedef struct {
 D threads,samples,handles;U sum;I gpu;D pid;U birth,ticks,ram;I base,cpu,cpu100,visible,handled,rule,attempts;W name[260];struct Managed*owner;U hot,cool,coolSince;D checks,manual;I excluded,gaming,balanced;
} Row;
static H widgets,properties;
static Row *rows,*scratch;
static D nr,capacity,oldCapacity,activeCount;
static Row **view;
static D count,viewCap;
static I tab,sortBy,descending;
static W filter[128];
static I pidOrder(const void*a,const void*b){
 const Row*x=a,*y=b;return (x->pid>y->pid)-(x->pid<y->pid);
}
static Row *byPid(Row*set,D size,D pid){
 D lo=0,hi=size;
 while(lo<hi){D m=lo+(hi-lo)/2;if(set[m].pid<pid)lo=m+1;else hi=m;}
 return lo<size&&set[lo].pid==pid?set+lo:0;
}
static I compareRows(const void*a,const void*b){
 const Row*x=*(Row*const*)a,*y=*(Row*const*)b;
 I c=0;
 switch(sortBy){
 case 0:c=lstrcmpiW(x->name,y->name);break;
 case 6:c=(I)x->threads-(I)y->threads;break;
 case 7:c=(x->ticks>y->ticks)-(x->ticks<y->ticks);break;
 case 8:c=x->gpu-y->gpu;break;
 case 9:c=(I)(x->samples?x->sum/x->samples:0)-(I)(y->samples?y->sum/y->samples:0);break;
 case 2:c=x->cpu-y->cpu;break;
 case 3:c=(x->ram>y->ram)-(x->ram<y->ram);break;
 case 4:c=x->base-y->base;break;
 case 5:c=(x->rule>=0)-(y->rule>=0);break;
 }
 if(!c)c=pidOrder(x,y);
 return descending?-c:c;
}
static I contains(Str s,Str q){
 if(!*q)return 1;
 I n=lstrlenW(q);W part[128];
 while(*s){lstrcpynW(part,s++,n+1);if(!lstrcmpiW(part,q))return 1;}
 return 0;
}
static void rebuild(void){
 if(nr>viewCap){
  Row**next=calloc(nr+128,sizeof *view);
  if(!next){count=0;return;}
  free(view);view=next;viewCap=nr+128;
 }
 count=0;
 for(D i=0;i<nr;i++){
  Row*r=rows+i;if(tab&&!r->visible)continue;
  if(*filter&&!contains(r->name,filter)){
   W num[24];fmt(num,L"%u",r->pid);if(!wcsstr(num,filter))continue;
  }
  view[count++]=r;
 }
 if(count>1)qsort(view,count,sizeof *view,compareRows);
}
static I visibleWindow(H w,L ignored){
 (void)ignored;
 if(!IsWindowVisible(w)||!GetWindowTextLengthW(w))return 1;
 L ex=GetWindowLongPtrW(w,-20);
 if((ex&0x80)||(!(ex&0x40000)&&GetWindow(w,4)))return 1;
 D cloaked=0,pid=0;
 if(!DwmGetWindowAttribute(w,14,&cloaked,4)&&cloaked)return 1;
 GetWindowThreadProcessId(w,&pid);
 Row*r=byPid(rows,nr,pid);
 if(r&&!r->visible){r->visible=1;activeCount++;}
 return 1;
}
static I grow(D n){
 if(n<capacity)return 1;
 D cap=capacity?capacity*2:512;
 Row*more=calloc(cap,sizeof *more);if(!more)return 0;
 if(n)memcpy(more,scratch,n*sizeof *more);
 free(scratch);scratch=more;capacity=cap;return 1;
}
static I nativeSnapshot(D*n){
 static B *buffer;static D bytes;D need=0;I rc;
 if(!ntList)return 0;
 for(;;){
  rc=ntList(5,buffer,bytes,&need);
  if((D)rc!=0xc0000004u)break;
  if(need>128*1024*1024||bytes>128*1024*1024)return 0;
  bytes=(need>bytes?need:bytes)+262144;
  free(buffer);buffer=calloc(1,bytes);if(!buffer){bytes=0;return 0;}
 }
 if(rc||!buffer||need>bytes)return 0;
 for(D off=0;off+sizeof(NativeRow)<=need;){
  NativeRow*p=(NativeRow*)(buffer+off);
  if(!grow(*n)||p->pid>0xffffffffu)return 0;
  Row*r=&scratch[(*n)++];zero(*r);
  r->handles=p->handles;r->threads=p->threads;r->pid=(D)p->pid;r->birth=p->birth;r->ticks=p->user+p->kernel;r->base=p->base;r->ram=p->working;
  if(p->name&&p->len){
   if((U)p->name<(U)buffer||(U)p->name>(U)buffer+need-p->len||p->len>need)return 0;
   D len=p->len/2;if(len>259)len=259;
   memcpy(r->name,p->name,len*2);r->name[len]=0;
  }else copy(r->name,r->pid?L"System":L"System Idle Process");
  if(!p->next)return 1;
  if(p->next<sizeof *p||p->next>need-off)return 0;
  off+=p->next;
 }
 return 0;
}
static I snapshot(D*n){
 *n=0;if(nativeSnapshot(n))return 1;
 *n=0;H snap=CreateToolhelp32Snapshot(2,0);
 if(snap==BAD)return 0;
 Entry e={0};e.size=sizeof e;
 I ok=Process32FirstW(snap,&e);
 while(ok){
  if(!grow(*n)){CloseHandle(snap);return 0;}
  Row*r=&scratch[(*n)++];zero(*r);
  r->threads=e.threads;r->pid=e.pid;r->base=e.base;copy(r->name,e.name);
  H h=OpenProcess(0x1000,0,r->pid);
  if(h){U a=0,b=0,c=0;GetProcessTimes(h,&r->birth,&a,&b,&c);r->ticks=b+c;CloseHandle(h);}
  ok=Process32NextW(snap,&e);
 }
 CloseHandle(snap);return *n!=0;
}
static void inspect(Row*r){
 if(!db.count||r->handled||!r->birth||!r->pid||r->pid==myPid)return;
 r->handled=1;
 for(D j=0;j<db.count;j++)if(!lstrcmpiW(r->name,leaf(db.rule[j].path))){
  Target target={r->pid,r->birth,{0}};H h;
  D err=acquire(&target,0,&h);
  if(err&&err!=1168&&++r->attempts<3){r->handled=0;return;}
  if(err){W m[384];fmt(m,L"%.220ls (%u)   Identity unavailable. Skipped [0x%08X].",r->name,r->pid,err);eventFor(m,1,r->pid,r->birth);return;}
  CloseHandle(h);r->rule=lookup(&db,target.path);
  if(r->rule>=0)applyRule(&target,&db.rule[r->rule],-1,0);
  return;
 }
}
static void syncRules(void){
 for(D i=0;i<nr;i++){
  Row*r=rows+i;r->rule=-1;if(!r->attempts)r->handled=1;
  for(D j=0;j<db.count;j++)if(!lstrcmpiW(r->name,leaf(db.rule[j].path))){
   Target t={r->pid,r->birth,{0}};H h;
   if(!acquire(&t,0,&h)){CloseHandle(h);r->rule=lookup(&db,t.path);}
   break;
  }
 }
 rebuild();
}
#include "metrics.h"
static D warningPid,warningMB;
static U warningBirth;
static I exceeded;
static void checkWarning(void){
 if(!warningMB)return;
 Row*r=byPid(rows,nr,warningPid);
 if(!r||!sameInstance(warningPid,warningBirth,r->pid,r->birth)){warningMB=0;return;}
 if(!r->ram)return;
 I above=r->ram>=(U)warningMB*1048576;
 if(above&&!exceeded){
  W msg[450];fmt(msg,L"%ls (%u)   Working set reached %u MiB (warning at %u MiB).",r->name,r->pid,(D)(r->ram/1048576),warningMB);
  eventFor(msg,1,r->pid,r->birth);
 }
 exceeded=above;
}
#ifdef PULSE_ENGINE
static void automate(U,I);
static I automaticNeeded(void);
static I scanGameWindows(void);
#else
#define automaticNeeded() 0
#define scanGameWindows() 0
#define automate(a,b) ((void)0)
#endif
static void refresh(void){
 static U previous;static I fault;
 I show=(IsWindowVisible(window)&&!IsIconic(window))||widgets||properties;
 if(!show&&!db.count&&!warningMB&&!automaticNeeded())return;
 D n;
 if(!snapshot(&n)){if(!fault)record(L"Process snapshot failed. Retrying.",1);fault=1;return;}
 fault=0;U now=GetTickCount64(),elapsed=now-previous;previous=now;
 qsort(scratch,n,sizeof *scratch,pidOrder);
 for(D i=0;i<n;i++){
  Row*r=scratch+i,*old=byPid(rows,nr,r->pid);
  r->cpu=r->cpu100=-1;r->rule=-1;
  if(old&&sameInstance(old->pid,old->birth,r->pid,r->birth)){
   r->owner=old->owner;r->checks=old->checks;r->hot=old->hot;r->cool=old->cool;r->coolSince=old->coolSince;r->manual=old->manual;
   r->samples=old->samples;r->sum=old->sum;r->handled=old->handled;r->rule=old->rule;r->attempts=old->attempts;
   if(elapsed&&ncpu&&r->ticks>=old->ticks){
    U pct=(r->ticks-old->ticks)/(elapsed*ncpu);
    r->cpu100=pct>10000?10000:(I)pct;r->cpu=r->cpu100/10;
    r->samples=old->samples+1;r->sum=old->sum+r->cpu;
   }
  }
  inspect(r);
 }
 Row*tmp=rows;rows=scratch;scratch=tmp;nr=n;
 if(show||scanGameWindows()){activeCount=0;EnumWindows(visibleWindow,0);}
 automate(now,0);
 checkWarning();
 D swap=capacity;capacity=oldCapacity;oldCapacity=swap;
 if(!show&&tab<2){count=0;if(view){free(view);view=0;viewCap=0;}}
 if(show){if(widgets)InvalidateRect(widgets,0,0);if(properties)InvalidateRect(properties,0,0);sampleMetrics();rebuild();InvalidateRect(window,0,0);}
}
