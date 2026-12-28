#pragma once
static I speed=1,maximized=1;
static const D intervals[]={750,1250,2500,5000};
typedef struct {I version,w,h,zoom,graphHidden,logHidden,logSize,rate,sort,reverse,noGpu,noMemory;} Layout;
static Layout saved;
static I validLayout(const Layout*p){
 return p->version==7&&p->w>=320&&p->w<=32768&&p->h>=240&&p->h<=32768&&
 (D)p->zoom<2&&(D)p->graphHidden<2&&(D)p->logHidden<2&&p->logSize>=70&&p->logSize<=32768&&
 (D)p->rate<COUNT(intervals)&&(D)p->sort<=9&&(D)p->reverse<2&&(D)p->noGpu<2&&(D)p->noMemory<2;
}
static void loadLayout(void){
 D n=sizeof saved;
 if(!RegGetValueW(HKCU,PREFKEY,L"Layout",8,0,&saved,&n)&&n==sizeof saved&&validLayout(&saved)){
  hideGpu=saved.noGpu;hideMemory=saved.noMemory;speed=saved.rate;logHeight=saved.logSize;hideLog=saved.logHidden;collapsed=saved.graphHidden;
  maximized=saved.zoom;width=saved.w;height=saved.h;sortBy=saved.sort;descending=saved.reverse;
 }
 Rect r;
 if(SystemParametersInfoW(48,0,&r,0)){
  width=minI(width,dip(r.r-r.l));height=minI(height,dip(r.b-r.t));
 }
}
static void saveLayout(void){
 struct {D size,flags,show;Point min,max;Rect normal;} p={0};
 p.size=sizeof p;if(!GetWindowPlacement(window,&p))return;
 Rect r=p.normal;
 Layout next={7,dip(r.r-r.l),dip(r.b-r.t),p.show==3||(p.flags&2)!=0,collapsed,hideLog,logHeight,speed,sortBy,descending,hideGpu,hideMemory};
 if(!IsWindowVisible(window))next.zoom=maximized;
 maximized=next.zoom;
 if(!validLayout(&next)||!memcmp(&next,&saved,sizeof next))return;
 H k;I rc=RegCreateKeyExW(HKCU,PREFKEY,0,0,0,2,0,&k,0);
 if(!rc){rc=RegSetValueExW(k,L"Layout",0,3,&next,sizeof next);RegCloseKey(k);}
 if(!rc)saved=next;
 else record(L"Cannot save the window layout.",1);
}
