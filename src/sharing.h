#pragma once
#include "game_picker_types.h"
static void ranges(W*,const Mask*,D);
static void smartAffinity(Str path){
 Mask all,fast;D hybrid;
 D countAll=physicalSelection(&all,0,&hybrid),countFast=physicalSelection(&fast,1,&hybrid);
 if(!countAll){warn(window,L"Windows did not provide CPU topology.");return;}
 H m=menu();W title[128];fmt(title,L"%u logical / %u physical / %u SMT siblings",nsets,countAll,nsets-countAll);
 item(m,0,title,0,1);divider(m);
 item(m,1,L"One thread per physical core",0,0);
 fmt(title,L"Fastest class only (%u cores)",countFast);
 item(m,2,title,0,!hybrid);I n=popup(m);if(!n)return;
 Profile*p=editProfile(path);if(!p)return;
 Mask mask=n==2?fast:all;
 W cpuList[96];ranges(cpuList,&mask,nsets);
 W text[1500];fmt(text,L"Switch %ls to Custom with %u CPUs using %ls?\n\nCPU %ls\n\nReplaces custom affinity and CPU Sets. Other custom fields are retained. This can reduce performance.",path,total(&mask),groups==1?L"hard affinity":L"CPU Sets",cpuList);
 if(!ask(window,text))return;
 Rule*r=&p->custom;r->value[AFF]=r->value[SETS]=0;zero(r->sets);zero(r->affinity);
 if(groups==1){r->affinity=mask;r->affLayout=ncpu;r->value[AFF]=1;}
 else{r->sets=mask;r->setLayout=layout;r->value[SETS]=1;}
 p->mode=CUSTOM_GAME;saveAutomation(0);
}
typedef struct {D magic,sum,mode,power,values[NK],topology,reserved;Mask aff,sets;} Pack;
static D packHash(const Pack*p){return hashBytes(&p->mode,sizeof(Pack)-8);}
static D topologyId(void){return layout^hashBytes(physicalCore,nsets);}
static I validPack(const Pack*p){
 if(p->magic!=0x31475050||p->sum!=packHash(p)||!p->mode||p->mode>LOW_GAME||p->mode==NO_GAME||p->reserved||p->power>1||p->values[CPU]==1)return 0;
 for(D k=0;k<NK;k++)if(p->values[k]>levels[k])return 0;
 if(p->mode!=CUSTOM_GAME){
  if(p->power)return 0;
  for(D k=0;k<NK;k++)if(p->values[k])return 0;
 }
 if(p->values[AFF]||p->values[SETS]){
  if(!nsets||p->topology!=topologyId())return 0;
  if(p->values[AFF]&&(groups!=1||!validAffinity(&p->aff,ncpu)))return 0;
  for(D i=nsets;i<MAXCPU;i++)if(has(&p->sets,i))return 0;
 }
 return 1;
}
static void shareProfile(Str path,I importing){
 static H dlg;
 if(!dlg)dlg=LoadLibraryExW(L"comdlg32.dll",0,0x800);
 I (*pick)(GameOpenFile*)=dlg?(void*)GetProcAddress(dlg,importing?"GetOpenFileNameW":"GetSaveFileNameW"):0;
 if(!pick){warn(window,L"File dialog unavailable.");return;}
 W file[PATHLEN]={0};GameOpenFile f={0};f.size=sizeof f;f.owner=window;f.file=file;f.maxFile=PATHLEN;
 f.title=importing?L"Import game profile":L"Export game profile";
 f.filter=L"Pulse profiles (*.pulse)\0*.pulse\0";f.defaultExt=L"pulse";f.index=1;
 f.flags=0x80000|0x800|8|4|(importing?0x1000:0);
 if(!pick(&f))return;
 W*ext=wcsrchr(file,L'.');
 if(!ext||lstrcmpiW(ext,L".pulse")){warn(window,L"Select a .pulse file.");return;}
 Pack pack={0};
 if(!importing){
  Profile*p=profile(&options,path);if(!p)return;
  pack.magic=0x31475050;pack.mode=p->mode;
  if(pack.mode==CUSTOM_GAME){
   pack.power=p->power;memcpy(pack.values,p->custom.value,sizeof pack.values);
   if(pack.values[AFF]||pack.values[SETS]){
    if(!nsets||(pack.values[AFF]&&p->custom.affLayout!=ncpu)||(pack.values[SETS]&&p->custom.setLayout!=layout)){warn(window,L"Reselect CPUs on this device before sharing.");return;}
    pack.topology=topologyId();pack.aff=p->custom.affinity;pack.sets=p->custom.sets;
   }
  }
  pack.sum=packHash(&pack);
  if(!validPack(&pack)||!writeBytes(file,&pack,sizeof pack)){warn(window,L"Could not export. Use a new file name and a valid profile.");return;}
  record(L"Profile exported without local paths or account data.",0);return;
 }
 H h=CreateFileW(file,0x80000000,1,0,3,0x80,0);D high=0,got=0;
 I ok=h!=BAD&&GetFileSize(h,&high)==sizeof pack&&!high&&ReadFile(h,&pack,sizeof pack,&got,0)&&got==sizeof pack&&validPack(&pack);
 if(h!=BAD)CloseHandle(h);
 if(!ok){warn(window,L"Invalid or incompatible profile. CPU masks require matching topology.");return;}
 W msg[2500],line[140];fmt(msg,L"Replace profile for %ls?\n\n%ls%ls\n",path,profileNames[pack.mode],pack.power?L" + system High Performance plan":L"");
 for(D k=0;k<NK;k++)if(pack.values[k]){
  if(k==AFF||k==SETS)fmt(line,L"\n%ls   %u CPUs",kinds[k],total(k==AFF?&pack.aff:&pack.sets));
  else fmt(line,L"\n%ls   %ls",kinds[k],labels[k][pack.values[k]-1]);
  lstrcpynW(msg+lstrlenW(msg),line,COUNT(msg)-lstrlenW(msg));
 }
 if(!ask(window,msg))return;
 Profile*p=editProfile(path);if(!p)return;
 p->mode=pack.mode;p->power=pack.power;memcpy(p->custom.value,pack.values,sizeof pack.values);
 p->custom.affinity=pack.aff;p->custom.sets=pack.sets;p->custom.affLayout=ncpu;p->custom.setLayout=layout;
 saveAutomation(0);
}
