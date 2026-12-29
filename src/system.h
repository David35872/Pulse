#pragma once
#include "menu.h"
static void settingsLink(Str uri){
 if((L)ShellExecuteW(window,L"open",uri,0,0,1)<=32)warn(window,L"Windows could not open this Settings page.");
}
#define GPUKEY L"Software\\Microsoft\\DirectX\\UserGpuPreferences"
static D gpuValue(Str path,W*buf,D cap){
 D n=cap*2;buf[0]=0;
 I err=RegGetValueW(HKCU,GPUKEY,path,2,0,buf,&n);
 if(err==2)return 0;
 return err;
}
static void preference(Str path,I choice){
 W prev[4096],next[4096],check[4096],msg[1600];D err=gpuValue(path,prev,COUNT(prev));
 if(err){failed(L"Cannot inspect graphics preference",err);return;}
 if(!gpuString(prev,choice,next,COUNT(next))){failed(L"Graphics preference too long",234);return;}
 if(gpuChoice(prev)==choice){record(L"The requested graphics preference is already stored.",0);return;}
 fmt(msg,L"Change the persistent Windows graphics preference for\n%ls?\n\nThis changes only GpuPreference in your user settings. Restart the target app. Windows and the driver decide which GPU is used. None removes the preference.",path);
 if(!ask(window,msg))return;
 err=gpuValue(path,check,COUNT(check));
 if(err||!samePath(prev,check)){failed(L"Preference changed externally. Try again.",err?err:13);return;}
 err=regWrite(GPUKEY,path,*next?next:0);
 if(!err)err=gpuValue(path,check,COUNT(check));
 if(err||!samePath(next,check)||gpuChoice(check)!=choice){failed(L"Graphics preference not verified. Use Windows Graphics settings.",err?err:13);return;}
 record(L"Graphics preference verified in the registry. Restart the app. Actual GPU use is not guaranteed.",0);
}
typedef struct {Guid id;W name[256];} Plan;
static Plan *plans;static D planCount;
static const Guid modes[]={
 {0x961cc777,0x2547,0x4f9d,{0x81,0x74,0x7d,0x86,0x18,0x1b,0x8a,0x7a}},
 {0,0,0,{0}},
 {0xded574b5,0x45a0,0x4f42,{0x87,0x37,0x46,0x34,0x5c,0x09,0xc2,0x38}}};
static const Str modeNames[]={L"Balanced Better Battery Life Overlay",L"Balanced (no overlay)",L"Balanced Max Performance Overlay"};
static I supply(void){B state[12];return GetSystemPowerStatus(state)&&state[0]<=1?state[0]:-1;}
static D readMode(I ac,Guid*value){
 if(ac==1&&readAC&&writeAC)return readAC(value);
 if(ac==0&&readDC&&writeDC)return readDC(value);
 return 50;
}
static I powerSource;
static H powerMenu(void){
 H m=menu();Guid*active=0;PowerGetActiveScheme(0,&active);
 free(plans);plans=0;planCount=0;
 item(m,0,L"Windows plans  /  system-wide",0,1);
 for(D i=0;;i++){
  Guid id;D len=16,rc=PowerEnumerate(0,0,0,16,i,&id,&len);
  if(rc==259)break;
  if(rc||len!=16||i>=50000){item(m,0,L"Could not list more power plans",0,1);break;}
  if(i%32==0){
   Plan*more=calloc(i+32,sizeof(Plan));if(!more)break;
   if(i)memcpy(more,plans,i*sizeof(Plan));
   free(plans);plans=more;
  }
  Plan*p=&plans[i];p->id=id;len=sizeof p->name;
  if(PowerReadFriendlyName(0,&id,0,0,(H)p->name,&len)||!p->name[0])fmt(p->name,L"Plan %08X-%04X-%04X",id.a,id.b,id.c);
  p->name[255]=0;
  W escaped[600];D j=0;
  for(D k=0;p->name[k];k++){if(p->name[k]==L'&')escaped[j++]=L'&';escaped[j++]=p->name[k];}
  escaped[j]=0;
  item(m,1000+i,escaped,active&&!memcmp(&id,active,16),0);planCount++;
 }
 if(active)LocalFree(active);
 divider(m);Guid cur;powerSource=supply();
 if(!readMode(powerSource,&cur)){
  item(m,0,powerSource?L"Power mode  /  plugged in":L"Power mode  /  on battery",0,1);
  for(D i=0;i<3;i++)item(m,700+i,modeNames[i],!memcmp(&cur,modes+i,16),0);
 }else item(m,0,L"Direct overlay API unavailable",0,1);
 item(m,704,L"Open Windows power settings...",0,0);return m;
}
static void manualPlan(void);
static void choosePower(I id){
 if(id==704){settingsLink(L"ms-settings:powersleep");return;}
 if(id>=1000&&(D)(id-1000)<planCount){
  Plan*p=&plans[id-1000];W msg[640];
  fmt(msg,L"Activate '%ls' for the entire computer?\n\nThis persists after the process exits. It is not a per-process rule.",p->name);
  if(!ask(window,msg))return;
  Guid *current=0;D rc=PowerSetActiveScheme(0,&p->id);
  if(!rc)rc=PowerGetActiveScheme(0,&current);
  if(rc||!current||memcmp(current,&p->id,16))failed(L"Active power plan not verified",rc?rc:13);
  else{manualPlan();record(L"System power plan changed and verified.",0);}
  if(current)LocalFree(current);
 }else if(id>=700&&id<703){
  if(!ask(window,L"Change the Windows power mode for the current power source system-wide? Windows can override this preference."))return;
  if(supply()!=powerSource){warn(window,L"Power source changed. Reopen this menu.");return;}
  const Guid *g=modes+id-700;Guid check;
  D rc=powerSource?writeAC(g):writeDC(g);
  if(!rc)rc=readMode(powerSource,&check);
  if(rc||memcmp(g,&check,16))failed(L"Power mode not verified",rc?rc:13);
  else record(L"Windows power mode preference verified. Effective mode may differ.",0);
 }
}
