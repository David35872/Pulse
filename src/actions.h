#pragma once
static void openProperties(const Target*),filterLog(D,U);
static void positionMask(void),syncMask(void);
static I chosenSet=-1;
static I customGrid;
static I busy,editing,always,editKind,page;
static Target picked;
static Rule work,copiedRule;
static Mask selection;
static D gridCount;
static void repaint(void){InvalidateRect(window,0,0);}
static void stopEdit(void){customGrid=0;editing=0;ShowWindow(maskBox,0);ShowWindow(search,tab<2);SetFocus(window);repaint();}
static void perform(I kind,D value,I persistent){
 if(kind==CPU&&value==1&&!ask(window,persistent?
  L"Always use Real Time for this executable? This can make Windows unresponsive on every launch, even at sign-in. High is safer. Save this rule anyway?":
  L"Real Time can prevent input and disk operations, make Windows unresponsive and cause data loss. High is safer. Continue?"))return;
 work.value[kind]=value;
 if(!value&&kind==AFF)zero(work.affinity);
 if(!value&&kind==SETS)zero(work.sets);
 if(persistent){
  if(!saveRule(&work))return;
  syncRules();
 }
 if(picked.pid&&value&&!applyRule(&picked,&work,kind,1))takeManual(&picked,kind);
 repaint();
}
static void finishCustom(void);
static void finishGrid(void){
 if(editKind==AFF){
  if(!total(&selection)){warn(window,L"Choose at least one logical processor.");return;}
  work.affinity=selection;work.affLayout=ncpu;
 }else{work.sets=selection;work.setLayout=layout;}
 if(customGrid){work.value[editKind]=1;stopEdit();finishCustom();return;}
 stopEdit();perform(editKind,1,always);
}
static void openGrid(I kind,I persist){
 if((kind==AFF&&(groups!=1||ncpu>64))||(kind==SETS&&!nsets)){
  warn(window,kind==AFF?L"A single affinity mask cannot cover multiple processor groups. Use CPU Sets instead.":L"CPU Set topology unavailable. Try CPU Affinity on a single group.");return;
 }
 gridCount=kind==AFF?ncpu:nsets;
 zero(selection);always=persist;editKind=kind;page=0;
 I loaded=0;
 if(persist&&work.value[kind]&&(kind==AFF?work.affLayout==ncpu:work.setLayout==layout)){
  selection=kind==AFF?work.affinity:work.sets;loaded=1;
 }else if(picked.pid){
  H h;D err=acquire(&picked,0,&h),v;
  if(!err){err=readSetting(h,kind,&v,&selection);CloseHandle(h);}
  if(err&&!persist){failed(L"Cannot read current processor selection",err);return;}
  loaded=!err;
 }
 if(!loaded&&kind==AFF)for(D i=0;i<gridCount;i++)flip(&selection,i);
 editing=1;chosenSet=-1;ShowWindow(search,0);positionMask();syncMask();ShowWindow(maskBox,5);SetFocus(window);repaint();
}
#include "options_menu.h"
static void ruleDetails(const Rule*r){
 W text[4096],line[256];copy(text,r->path);
 for(D k=0;k<NK;k++)if(r->value[k]){
  if(k==AFF||k==SETS)fmt(line,L"\n\n%ls    %u selected",kinds[k],total(k==AFF?&r->affinity:&r->sets));
  else fmt(line,L"\n\n%ls    %ls",kinds[k],labels[k][r->value[k]-1]);
  lstrcpynW(text+lstrlenW(text),line,(I)COUNT(text)-lstrlenW(text));
 }
 MessageBoxW(window,text,L"Always rule",64);
}
static void context(D index,I only){
 if(index>=count||tab>1||editing||busy)return;
 busy=1;zero(picked);zero(work);H h=0;
 {
  Row*r=view[index];picked.pid=r->pid;picked.birth=r->birth;
  D err=acquire(&picked,0,&h);
  if(err){
   W msg[512];fmt(msg,L"%ls  (%u)\n\nRead-only. Pulse blocks critical processes, its own process, other users and sessions, and unverified identities. If this is your own elevated app, exit Pulse and use Run as administrator.\n\nError 0x%08X",r->name,r->pid,err);
   warn(window,msg);busy=0;return;
  }
  I at=lookup(&db,picked.path);if(at>=0)work=db.rule[at];else copy(work.path,picked.path);
 }
 H root=menu();
 for(I k=0;k<NK;k++){
  if(only>=0&&k!=only)continue;
  H branch=menu();D current=0;Mask initial;D err=h?readSetting(h,k,&current,&initial):50;
  for(I persist=0;persist<=1;persist++){
   H choices=menu();D value=persist?work.value[k]:current;
   I base=100+k*30+persist*15;
   if(persist){item(choices,base,L"None",!value,!value);divider(choices);}
   if(!persist&&err)item(choices,0,L"Current value unavailable",0,1);
   if(!persist&&!err&&k==ECO&&!current)item(choices,0,L"Currently managed by Windows",0,1);
   if(k==AFF||k==SETS){
    W label[80];I blocked=k==AFF?(groups!=1||ncpu>64):!nsets;
    if(blocked)item(choices,0,k==AFF?L"Multiple groups - use CPU Sets":L"CPU Sets unavailable",0,1);
    else{
     if(value)fmt(label,L"Select CPUs...   (%u selected)",total(persist?(k==AFF?&work.affinity:&work.sets):&initial));
     else copy(label,L"Select CPUs...");
     item(choices,base+1,label,0,0);
     if(k==AFF&&ncpu<=24&&(!err||persist)){
      divider(choices);
      U bits=persist&&value?work.affinity.bits[0]:err?(1ULL<<ncpu)-1:initial.bits[0];
      for(D j=0;j<ncpu;j++){
       W core[32];fmt(core,L"CPU %u",j);
       item(choices,800+persist*64+j,core,(I)((bits>>j)&1),0);
      }
     }
    }
   }else{
    for(D j=1;j<=levels[k];j++)item(choices,base+j,labels[k][j-1],j==value,0);
    if(k==MEM)item(choices,0,L"Lowest = Very Low in Windows",0,1);
    if(k==ECO)item(choices,0,L"Execution speed (EcoQoS)",0,1);
   }
   sub(branch,choices,persist?L"Always":L"Current");
  }
  sub(root,branch,kinds[k]);
  if(k==GPU){
   W stored[4096];D readError=gpuValue(work.path,stored,COUNT(stored));
   I choice=readError?-1:gpuChoice(stored);
   H pref=menu();
   if(choice<0)item(pref,0,L"Stored preference unavailable",0,1);
   item(pref,400,L"None",choice==0,0);divider(pref);
   item(pref,401,L"System Default",choice==1,0);
   item(pref,402,L"Power Saving",choice==2,0);
   item(pref,403,L"High Performance",choice==3,0);divider(pref);
   item(pref,404,L"Windows Graphics settings...",0,0);sub(root,pref,L"GPU Preference");
  }
 }
 if(h)CloseHandle(h);
 if(only<0){
 divider(root);
 sub(root,powerMenu(),L"Power Profile");
 Profile*pr=profile(&options,work.path);
 item(root,639,L"Exclude from Pulse Balance",pr&&pr->excluded,0);
 sub(root,gameItems(work.path),L"Game Optimization");
 divider(root);
 item(root,603,L"Copy Rules",0,!fields(&work));
 item(root,604,L"Paste Rules...",0,!fields(&copiedRule));
 item(root,602,L"Remove All Rules...",0,!fields(&work));
 divider(root);
 {
  H warning=menu();
  if(warningMB)item(warning,610,L"Turn off current warning",0,0);
  else item(warning,610,L"Off",1,1);
  for(I i=0;i<6;i++){
   W text[32];fmt(text,L"%u MiB",512u<<i);
   item(warning,611+i,text,warningMB==(512u<<i)&&sameInstance(picked.pid,picked.birth,warningPid,warningBirth),0);
  }
  sub(root,warning,L"Memory Warning (one process)");
 }
 {item(root,606,L"Properties...     Enter",0,0);item(root,607,L"Show in Log",0,0);}
 item(root,605,L"Open file location",0,0);
 item(root,600,L"Executable path...",0,0);
 if(fields(&work)){item(root,601,L"View saved settings...",0,0);}
 }
 processMenu=1;
 repaint();UpdateWindow(window);if(widgets){InvalidateRect(widgets,0,0);UpdateWindow(widgets);}
 I action=popup(root);
 processMenu=0;
 repaint();if(widgets)InvalidateRect(widgets,0,0);
 if(action>=100&&action<100+NK*30){
  I code=action-100,k=code/30,persist=(code%30)/15,v=code%15;
  if((k==AFF||k==SETS)&&v)openGrid(k,persist);
  else perform(k,v,persist);
 }else if(action>=639&&action<=654)gameAction(work.path,action);
 else if(action==600)MessageBoxW(window,work.path,L"Executable path",64);
 else if(action>=610&&action<=616){
  if(action==610){warningMB=0;record(L"Session memory warning disabled.",0);}
  else if(ask(window,L"Log when this process reaches the selected working set size? This replaces any previous warning for this session. No memory limit will be imposed.")){
   warningPid=picked.pid;warningBirth=picked.birth;warningMB=512u<<(action-611);exceeded=0;
   eventFor(L"Memory warning enabled for this instance.",0,warningPid,warningBirth);checkWarning();
  }
 }
 else if(action==606)openProperties(&picked);
 else if(action==607)filterLog(picked.pid,picked.birth);
 else if(action==603){copiedRule=work;record(L"Rules copied within Pulse.",0);}
 else if(action==604&&fields(&copiedRule)&&ask(window,L"Replace this executable's Always rules with the copied settings for future launches?")){
  if(copiedRule.value[CPU]!=1||ask(window,L"The copied rule requests Real Time. Windows could become unresponsive on each launch. Continue?")){
   work=copiedRule;copy(work.path,picked.path);if(saveRule(&work))syncRules();
  }
 }
 else if(action==605){
  W dir[PATHLEN];copy(dir,work.path);W*end=wcsrchr(dir,L'\\');
  if(end){end[1]=0;if((L)ShellExecuteW(window,L"explore",dir,0,0,1)<=32)warn(window,L"Could not open the containing directory.");}
 }
 else if(action==601)ruleDetails(&work);
 else if(action==602&&ask(window,L"Delete all Always settings for this file? Current instances and Windows preferences will not be changed.")){
  zero(work.value);if(saveRule(&work))syncRules();
 }else if(action==404)settingsLink(L"ms-settings:display-advancedgraphics");
 else if(action>=400&&action<=403)preference(picked.path,action-400);
 else if(action>=800&&action<928){
  openGrid(AFF,action>=864);
  if(editing){flip(&selection,(action-800)%64);finishGrid();}
 }else if(action>=700)choosePower(action);
 busy=0;repaint();
}
