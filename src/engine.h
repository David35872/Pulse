#pragma once
#include "preferences.h"
typedef struct Managed {
 struct Managed*next;
 Target id;
 Rule original,applied;
 Str title;
 D rolledBack,mode,attempted,owned,skipped,failedBits;
 I balanced,storeChecked,storeGame;
 U retry;
} Managed;
static Managed*managed;
static D detectedCount,balancedCount,gamingCount;
static const Guid performance={0x8c5e7fda,0xe8bf,0x4a96,{0x9a,0x85,0xa6,0xe2,0x3a,0x8c,0x63,0x5c}};
static Guid priorPlan;
static I requestedPlan,ownPlan;
static void notifyGame(Str);
static void manualPlan(void){ownPlan=0;}
static D foregroundPid(void){
 D id=0;H w=GetForegroundWindow();if(w)GetWindowThreadProcessId(w,&id);return id;
}
static void autoEvent(Target*t,Str label,D code){
 W msg[512];
 if(code)fmt(msg,L"%.124ls (%u)   %.280ls [0x%08X]",leaf(t->path),t->pid,label,code);
 else fmt(msg,L"%.124ls (%u)   %.280ls",leaf(t->path),t->pid,label);
 eventFor(msg,!!code,t->pid,t->birth);
}
static D activeScheme(Guid*id){
 Guid*g=0;D rc=PowerGetActiveScheme(0,&g);if(rc)return rc;
 if(!g)return 13;
 *id=*g;LocalFree(g);return 0;
}
static void sharedPlan(I need,I force){
 static U retryAt;
 if(need==requestedPlan&&!force&&(need||!ownPlan||GetTickCount64()<retryAt))return;

 if(!need&&!ownPlan){requestedPlan=0;return;}
 Guid actual={0},to=performance;D rc=activeScheme(&actual);
 if(need){
  requestedPlan=1;
  if(!rc&&!memcmp(&actual,&performance,16))return;
  ownPlan=0;
  if(!rc)priorPlan=actual;
 }else{
  if(!rc&&(memcmp(&actual,&performance,16)||(!options.restore&&!force))){
   record(L"Power profile retained due to external change or session preference.",0);
   ownPlan=requestedPlan=0;return;
  }
  to=priorPlan;
 }
 if(!rc){
  rc=PowerSetActiveScheme(0,&to);
  if(!rc){
   if(need)ownPlan=1;
   rc=activeScheme(&actual);
   if(!rc&&memcmp(&actual,&to,16))rc=13;
   if(!rc&&!need)ownPlan=0;
  }
 }
 if(rc){
  W msg[192];fmt(msg,L"Power profile %ls failed verification [0x%08X]. Check Windows power settings.",need?L"activation":L"restore",rc);record(msg,1);
 }else record(need?L"High Performance activated and verified.":L"Previous power plan restored and verified.",0);
 if(!need){requestedPlan=0;retryAt=rc?GetTickCount64()+30000:0;}
}
static D captureValue(H h,D k,Rule*r){
 r->affLayout=ncpu;r->setLayout=layout;
 return readSetting(h,k,r->value+k,k==AFF?&r->affinity:&r->sets);
}
static I equalField(D k,const Rule*a,const Rule*b){
 if(a->value[k]!=b->value[k])return 0;
 if(k==AFF)return !memcmp(&a->affinity,&b->affinity,sizeof(Mask));
 if(k==SETS)return !memcmp(&a->sets,&b->sets,sizeof(Mask));
 return 1;
}
static void copyField(Rule*dst,const Rule*src,D k){
 dst->value[k]=src->value[k];
 if(k==AFF){dst->affLayout=src->affLayout;dst->affinity=src->affinity;}
 if(k==SETS){dst->setLayout=src->setLayout;dst->sets=src->sets;}
}
static D revertValue(H h,D k,const Rule*r){
 if(k==ECO&&!r->value[k]){
  Throttle th={1,0,0};Rule check={0};
  if(!setInfo||!getInfo)return 50;
  if(!getInfo(h,4,&th,sizeof th))return last();
  th.control&=~1u;th.state&=~1u;
  if(!setInfo(h,4,&th,sizeof th))return last();
  D rc=captureValue(h,ECO,&check);
  return rc?rc:check.value[ECO]?13:0;
 }
 return applySetting(h,k,r);
}
static void logField(Managed*m,D k,Str action,D rc){
 W msg[300];fmt(msg,L"%ls / %ls",kinds[k],action);autoEvent(&m->id,msg,rc);
}
static I restoreField(Managed*m,H h,D k){
 D bit=1u<<k;if(!(m->owned&bit))return 1;
 Rule cur={0};D rc=captureValue(h,k,&cur);
 if(!rc&&!equalField(k,&cur,&m->applied)){
  m->skipped|=bit;logField(m,k,L"changed externally, left untouched",0);
 }else{
  if(!rc)rc=revertValue(h,k,&m->original);
  logField(m,k,rc?L"restore not verified":L"restored and verified",rc);
  if(rc)return 0;
 }
 m->owned&=~bit;return 1;
}
static I setTemp(Managed*m,H h,D k,const Rule*r,I balancing){
 D bit=1u<<k,rc=captureValue(h,k,&m->original);
 copyField(&m->applied,r,k);m->attempted|=bit;
 if(!rc&&equalField(k,r,&m->original))return 1;
 if(!rc&&k==CPU&&m->original.value[k]==1){
  m->skipped|=bit;return 0;
 }
 if(!rc&&balancing){if(m->original.value[k]!=4)return 0;D fg=foregroundPid();if(!fg||fg==m->id.pid)return 0;}
 if(!rc){
  rc=applySetting(h,k,r);
  if(!rc)m->owned|=bit;
  else{
   Rule current={0};
   if(!captureValue(h,k,&current)&&equalField(k,&current,r)){m->owned|=bit;rc=0;}
  }
 }
 if(rc)m->failedBits|=bit;
 logField(m,k,rc?L"not verified":balancing?L"Pulse Balance reduced to Below Normal, verified":L"game profile verified",rc);
 return !rc;
}
static I configuredImage(Str name){
 for(D j=0;j<options.count;j++)if(!lstrcmpiW(name,leaf(options.entries[j].custom.path)))return 1;
 return 0;
}
static Managed*track(Row*r){
 Managed*m=calloc(1,sizeof *m);
 if(!m)return 0;
 m->id.pid=r->pid;m->id.birth=r->birth;
 H h;D rc=acquire(&m->id,0,&h);
 if(!rc)CloseHandle(h);
 if(rc||excludedBinary(m->id.path)||hasText(m->id.path,L"\\Windows\\")||!executablePath(m->id.path)){
  if(rc&&r->checks==2){copy(m->id.path,r->name);autoEvent(&m->id,L"Automation skipped, identity unavailable",rc);}
  r->checks=rc?r->checks+1:3;free(m);return 0;
 }
 m->title=detectTitle(m->id.path);m->next=managed;managed=m;r->owner=m;return m;
}
#include "smart.h"
static I scanGameWindows(void){return (options.detect&1)&&(options.detect&(2|OTHER_STORES))&&(options.optimize||options.balance);}
static I automaticNeeded(void){return options.balance||options.optimize||managed||ownPlan;}
static void reconcile(Row*r,Managed*m,D mode,Profile*p,D fg,U now,I heavy,I quitting){
 I idx=lookup(&db,m->id.path);
 D manual=r->manual;
 if(idx>=0)for(D k=0;k<NK;k++)if(db.rule[idx].value[k])manual|=1u<<k;
 m->skipped|=r->manual;
 I exempt=r->excluded||!fg||fg==r->pid||manual&1||m->skipped&1||(!options.balance&&!backgroundApp(r->name))||broadcast(r->name)||quitting;
 Rule desired={0};preset(mode,&desired,p);
 if(m->rolledBack!=mode)m->rolledBack=0;
 if(m->rolledBack){mode=0;zero(desired);exempt=1;}
 if(desired.value[CPU])exempt=1;
 I reduce=!exempt&&heavy&&now>=r->cool;
 if(m->balanced&&!exempt&&r->coolSince==0&&!mode)return;
 if(!reduce&&!mode&&!m->owned){m->mode=m->attempted=m->failedBits=0;return;}
 if(!quitting&&now<m->retry)return;
 if(!m->balanced&&mode==m->mode&&mode){
  I dirty=0;
  for(D k=0;k<NK;k++){
   D b=1u<<k;
   if((m->attempted&b)&&!equalField(k,&desired,&m->applied)){
    m->attempted&=~b;m->failedBits&=~b;dirty=1;
   }
   if((m->owned&b)&&((manual&b)||!equalField(k,&desired,&m->applied)))dirty=1;
   if(desired.value[k]&&!((manual|m->skipped|m->attempted)&b))dirty=1;
  }
  if(!dirty)return;
 }
 H h;D rc=acquire(&m->id,1,&h);
 if(rc){m->retry=now+30000;autoEvent(&m->id,L"Automation access denied",rc);return;}
 m->retry=0;
 if(m->balanced){
  if(!restoreField(m,h,CPU)){m->retry=now+10000;CloseHandle(h);return;}
  m->balanced=0;r->cool=now+1000*options.cooldown;r->hot=0;reduce=0;m->attempted=0;
 }
 if(m->mode!=mode){m->attempted=m->failedBits=0;m->mode=mode;}
 for(D k=0;k<NK;k++){
  D b=1u<<k;
  if((m->owned&b)&&((manual&b)||!equalField(k,&desired,&m->applied))){
   if(!restoreField(m,h,k)){m->retry=now+10000;m->failedBits|=b;continue;}
   m->attempted&=~b;m->failedBits&=~b;
  }
  if(mode&&desired.value[k]&&!((manual|m->skipped|m->attempted|m->owned)&b))setTemp(m,h,k,&desired,0);
 }
 if(mode>=COMP_GAME&&m->failedBits){
  m->rolledBack=mode;
  autoEvent(&m->id,L"Preset incomplete. Rolling back verified changes. Switch profile to retry.",13);
  for(D k=0;k<NK;k++)if(!restoreField(m,h,k))m->retry=now+10000;
  m->mode=0;
 }
 if(reduce&&!r->coolSince&&!(m->skipped&1)){
  Rule limit={0};limit.value[CPU]=5;
  if(setTemp(m,h,CPU,&limit,1)&&(m->owned&1))m->balanced=1;
  else r->cool=now+1000*options.cooldown;
 }
 CloseHandle(h);
}
static void automate(U now,I quitting){
 static U lastSample;
 I stale=now>lastSample+6500;lastSample=now;
 D fg=foregroundPid(),load=0;I power=0;
 backgroundSession=!quitting&&options.optimize&&gamingCount&&(options.detect&QUIET_BACKGROUND);
 I streaming=0;
 for(D i=0;i<nr;i++)if(broadcast(rows[i].name)){streaming=1;break;}
 detectedCount=balancedCount=gamingCount=0;
 Managed**link=&managed;
 while(*link){
  Managed*m=*link;Row*r=byPid(rows,nr,m->id.pid);
  if(r&&!r->birth){link=&m->next;continue;}
  if(!r||!sameInstance(r->pid,r->birth,m->id.pid,m->id.birth)){
   if(m->mode)autoEvent(&m->id,L"Game closed, per-process settings expired.",0);
   *link=m->next;free(m);
  }else{r->owner=m;link=&m->next;}
 }
 for(D i=0;i<nr;i++)if(rows[i].pid&&rows[i].cpu100>0)load+=rows[i].cpu100;
 load/=100;
 for(D i=0;i<nr;i++){
  Row*r=rows+i;Managed*m=r->owner;
  r->excluded=r->gaming=r->balanced=0;
  if(!r->birth||r->pid<=4||r->pid==myPid)continue;
  I pressure=pressureState(&options,load,r->cpu100,m&&m->balanced);
  if(backgroundApp(r->name)&&r->cpu100>=200)pressure=1;
  if((!options.balance&&!backgroundApp(r->name))||fg==r->pid||!fg||pressure<1||now<r->cool)r->hot=0;
  else if(stale||!r->hot)r->hot=now;
  if(pressure>=0)r->coolSince=0;
  else if(m&&m->balanced&&!r->coolSince)r->coolSince=now;
  I heavy=r->hot&&now>=r->hot+1000*options.delay;
  if(!m&&!quitting&&!locked&&r->checks!=3){
   I candidate=scanGameWindows()&&r->visible;
   if((heavy||candidate)&&r->checks==4)r->checks=0;
   if(r->checks<3){
    if(heavy||candidate||((options.optimize||options.balance)&&(options.detect&1)&&knownImage(r->name))||
       (options.count&&configuredImage(r->name)))m=track(r);
    else r->checks=4;
   }
  }
  if(!m)continue;
  Profile*p=profile(&options,m->id.path);Str title=m->title;
  if(!title&&scanGameWindows()&&r->visible&&!m->storeChecked){
   m->storeChecked=1;
   if(storeCandidate(m->id.path)){
    if(storeFolder(m->id.path)||epicMarker(m->id.path))m->storeGame|=2;
    if(extraFolder(m->id.path))m->storeGame|=OTHER_STORES;
   }
  }
  if(!title&&(options.detect&1)&&(options.detect&m->storeGame))title=leaf(m->id.path);
  D game=gameMode(&options,p,title);
  if(game==SMART_GAME)game=chooseSmart(leaf(m->id.path),ncpu,streaming);
  if(game)detectedCount++;
  r->excluded=(p&&p->excluded)||(options.protect&&game);
  D mode=quitting||locked||!options.optimize?0:game;
  if(m->balanced&&r->coolSince&&now-r->coolSince<2500&&!quitting&&options.balance&&!r->excluded&&fg&&fg!=r->pid&&!r->manual&&!mode&&r->rule<0){balancedCount++;r->balanced=1;continue;}
  D before=m->mode;
  reconcile(r,m,mode,p,fg,now,heavy,quitting||locked);
  if(m->balanced){balancedCount++;r->balanced=1;}
  if(m->rolledBack){r->gaming=3;continue;}
  if(mode&&m->mode==mode){
   if(m->failedBits&&m->failedBits==m->attempted&&!m->owned){
    r->gaming=3;
    if(before!=mode)autoEvent(&m->id,L"Profile unavailable. No settings verified.",0);
    continue;
   }
   gamingCount++;r->gaming=m->failedBits?2:1;
   if(before!=mode){
    Str name=title?title:leaf(m->id.path);
    Str label=profileNames[mode];
    W msg[420];fmt(msg,L"%ls - %.275ls%ls",label,name,m->failedBits?L" (partial, see log)":L"");
    autoEvent(&m->id,msg,0);if(options.notify)notifyGame(msg);
   }
   if((mode==PERF_GAME&&options.performancePower)||(mode==CUSTOM_GAME&&p&&p->power))power=1;
  }
 }
 sharedPlan(power,quitting||(!options.optimize&&ownPlan&&requestedPlan));
}
static void takeManual(Target*t,I kind){
 Row*r=byPid(rows,nr,t->pid);
 if(!r||r->birth!=t->birth)return;
 D bit=1u<<kind;r->manual|=bit;
 if(r->owner){Managed*m=r->owner;m->owned&=~bit;m->failedBits&=~bit;m->skipped|=bit;if(kind==CPU)m->balanced=0;}
}
