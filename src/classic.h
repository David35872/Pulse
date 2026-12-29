#pragma once
#define SURFACE 0x19191b
#define FRAME 0x454549
#define STRIP 0x353538
#define GREEN 0x76dc41
#define ORANGE 0xffb74e
#define VIOLET 0x9994ff
static I toolbarY(void){return collapsed?26:122;}
static W decimalMark[5]=L".";
static void meterText(W*buf,I v){
 if(v<0)lstrcpynW(buf,L"-",20);
 else _snwprintf(buf,19,L"%d%ls%d%%",v/10,decimalMark,v%10);
}
#include "hover.h"
static I reading(const Sample*s,I type){return type==0?s->cpu:type==1?s->gpu:s->ram;}
static I hideGpu,hideMemory;
static void drawTrend(I cursor){
 I w=width-236+75*(hideGpu+hideMemory);
 box(4,4,w,91,0,0x29292c);
 for(I i=0;i<5;i++)box(4,5+i*22,w,1,0,0x404044);
 for(I i=0;i<=19;i++)box(4+i*(w-1)/19,4,1,91,0,0x39393c);
 fillCpu(w);
 for(I i=0;i<points;i++)if(trend[i].marker)box(4+(w-3)*(96-points+i)/95,5,3,88,0,0x89732c);
 static const D colors[]={GREEN,ORANGE,VIOLET};
 static const Str names[]={L"CPU",L"GPU peak",L"Memory"};
 for(I j=2;j>=0;j--){
  H pen=CreatePen(0,px(j==0?2:1),rgb(colors[j])),old=SelectObject(canvas,pen);
  Point path[96];I n=0;
  for(I i=0;i<points;i++){
   I value=reading(trend+i,j);
   if(value<0){if(n>1)Polyline(canvas,path,n);n=0;continue;}
   path[n].x=px(chartX(i,w));path[n++].y=px(chartY(value));
  }
  if(n>1)Polyline(canvas,path,n);
  SelectObject(canvas,old);DeleteObject(pen);
  if((j==1&&hideGpu)||(j==2&&hideMemory))continue;
  I x=w+8+(j-(j==2?hideGpu:0))*75,v=points?reading(trend+points-1,j):-1;W value[24];
  meterText(value,v);
  box(x,4,73,91,0,STRIP);label(x,5,73,21,names[j],5,INK,1);
  box(x+10,29,53,37,0,0x48484b);
  if(v>0){I h=maxI(1,v*37/1000);box(x+10,66-h,53,h,0,colors[j]);}
  label(x,68,73,24,value,2,colors[j],1);
 }
 label(12,6,w-96,18,L"System history",5,INK,0);
 label(w-62,5,60,18,L"100%",5,MUTED,2);
 label(w-62,38,60,18,L"50%",5,MUTED,2);
 chartOverlay(w,cursor);
}
typedef struct {D pid;U birth,stamp;W user[96],aff[96],sets[96];D cpu,gpu,eco;H icon;} Detail;
static Detail cache[192];
static void ranges(W*out,const Mask*m,D limit){
 I pos=0;out[0]=0;
 for(D i=0;i<limit;i++)if(has(m,i)){
  D a=i;while(i+1<limit&&has(m,i+1))i++;
  if(pos>72){lstrcpynW(out+pos,L"...",4);return;}
  if(pos)out[pos++]=L',';
  if(i==a)_snwprintf(out+pos,16,L"%u",i);
  else _snwprintf(out+pos,16,L"%u-%u",a,i);
  pos=lstrlenW(out);
 }
}
static Detail* details(Row*r){
 Detail*d=cache;U now=GetTickCount64();
 for(D i=0;i<COUNT(cache);i++){
  if(sameInstance(cache[i].pid,cache[i].birth,r->pid,r->birth)){d=cache+i;break;}
  if(cache[i].stamp<d->stamp)d=cache+i;
 }
 I fresh=!sameInstance(d->pid,d->birth,r->pid,r->birth);
 if(!fresh&&now-d->stamp<700)return d;
 if(fresh){
  if(d->icon)DestroyIcon(d->icon);
  zero(*d);d->pid=r->pid;d->birth=r->birth;copy(d->user,L"-");
 }
 d->stamp=now;d->cpu=d->gpu=d->eco=0;copy(d->aff,L"-");copy(d->sets,L"-");
 if(!r->birth||!r->pid)return d;
 H h=OpenProcess(0x1400,0,r->pid);if(!h)h=OpenProcess(0x1000,0,r->pid);
 if(!h)return d;
 U born,a,b,c;
 if(!GetProcessTimes(h,&born,&a,&b,&c)||born!=r->birth){CloseHandle(h);return d;}
 if(fresh){
  U user[64];D len=96,dl=128,use;W domain[128],name[96];
  if(tokenInfo(h,1,user,sizeof user)&&LookupAccountSidW(0,(H)user[0],name,&len,domain,&dl,&use))copy(d->user,name);
  W path[PATHLEN];len=PATHLEN;
  if(QueryFullProcessImageNameW(h,0,path,&len)&&path[1]==L':'&&len<260){
   struct {H icon;I index;D attr;W display[260],type[80];} info={0};
   if(SHGetFileInfoW(path,0,&info,sizeof info,0x101))d->icon=info.icon;
  }
 }
 Mask m;D v;
 readSetting(h,CPU,&d->cpu,&m);readSetting(h,GPU,&d->gpu,&m);readSetting(h,ECO,&d->eco,&m);
 if(!readSetting(h,AFF,&v,&m))ranges(d->aff,&m,ncpu);
 if(!readSetting(h,SETS,&v,&m))ranges(d->sets,&m,nsets);
 CloseHandle(h);return d;
}
static const Str heads[]={L"Process name",L"User",L"PID",L"Rules",L"Priority class",L"GPU priority",L"CPU affinity",L"CPU sets",L"CPU %",L"CPU avg",L"GPU %",L"Status",L"Threads",L"Memory",L"CPU time"};
static const I sortKeys[]={0,-1,1,5,4,-1,-1,-1,2,9,8,-1,6,3,7};
static I column(I j){
 static const I sizes[]={170,108,66,74,108,104,101,88,67,70,64,92,70,100,94};
 I span=maxI(1320,width)-24;
 if(j==15)return span+5-horizontal;
 I x=5-horizontal;
 for(I k=0;k<j;k++)x+=span*sizes[k]/1376;
 return x;
}
static void cell(I j,I y,Str value,D color){
 I end=column(j+1),start=column(j)+(j?5:22);
 label(start,y,end-start-4,rowH,value,5,color,j==2||j==6||j==7||(j>=8&&j!=11)?2:0);
}
static void drawRow(Row*r,I ix,I y){
 I chosen=selected==(I)r->pid&&selBirth==r->birth;
 D ink=chosen?0xffffff:0xe9e9ed;
 if(chosen||ix==hover)box(5,y,width-24,rowH,0,chosen?0x505054:0x303033);
 Detail*d=details(r);W t[120];
 H rowIcon=r->pid==myPid?pulseIcon(px(16)):d->icon;
 if(rowIcon)DrawIconEx(canvas,px(7-horizontal),px(y+2),rowIcon,px(16),px(16),0,0,3);
 else box(10-horizontal,y+6,8,8,2,r->visible?GREEN:0x737378);
 cell(0,y,r->name,ink);cell(1,y,d->user,ink);
 fmt(t,L"%u",r->pid);cell(2,y,t,ink);
 if(r->rule>=0&&(D)r->rule<db.count){
  Rule*rule=db.rule+r->rule;fmt(t,L"%ls%u saved",r->excluded?L"X  ":L"",fields(rule));cell(3,y,t,GREEN);
 }
 cell(4,y,d->cpu?labels[CPU][d->cpu-1]:L"-",ink);
 cell(5,y,d->gpu?labels[GPU][d->gpu-1]:L"-",ink);
 cell(6,y,d->aff,ink);cell(7,y,d->sets,ink);
 meterText(t,r->cpu);cell(8,y,t,r->cpu>100?GREEN:ink);
 meterText(t,r->samples?(I)(r->sum/r->samples):-1);cell(9,y,t,ink);
 meterText(t,r->gpu);cell(10,y,t,r->gpu>100?ORANGE:ink);
 if(r->excluded&&r->rule<0)cell(3,y,L"X",GREEN);
 cell(11,y,r->balanced?L"Balanced":r->gaming==3?L"Unavailable":r->gaming==2?L"Gaming *":r->gaming?L"Gaming":d->eco==1?L"Efficiency":r->visible?L"Visible":L"",ink);
 fmt(t,L"%u",r->threads);cell(12,y,t,ink);
 if(r->ram)fmt(t,L"%u K",(D)(r->ram/1024));else copy(t,L"-");
 cell(13,y,t,ink);
 U sec=r->ticks/10000000;
 fmt(t,L"%u:%02u:%02u",(D)(sec/3600),(D)(sec/60%60),(D)(sec%60));cell(14,y,t,ink);
}
static void consoleView(void){
 clamp();W t[256];I top=toolbarY(),bottom=logTop();
 if(!collapsed){SetViewportOrgEx(canvas,0,px(23),0);drawTrend(graphX);SetViewportOrgEx(canvas,0,0,0);}
 box(0,top,width,31,0,STRIP);
 for(I i=0;i<2;i++){
  box(tx[i],top+3,tx[i+1]-tx[i]-2,26,0,tab==i?SURFACE:0x414145);
  if(processMenu&&tab==i){fmt(t,L"%ls (paused)",tabs[i]);}
  label(tx[i],top+3,tx[i+1]-tx[i]-2,25,processMenu&&tab==i?t:tabs[i],0,INK,1);
  if(tab==i)box(tx[i],top+2,tx[i+1]-tx[i]-2,2,0,GREEN);
 }
 box(width-326,top+4,72,23,4,FRAME);
 label(width-326,top+4,72,23,frozen?L"Resume":L"Pause",0,INK,1);
 box(width-250,top+4,96,23,4,FRAME);
 label(width-250,top+4,96,23,collapsed?L"Show graph":L"Hide graph",0,INK,1);
 box(width-150,top+4,145,23,0,SOFT);label(width-148,top+4,36,23,L"Find",5,MUTED,1);
 box(4,top+33,width-8,bottom-top-35,0,SURFACE);
 box(4,bodyY-24,width-8,24,0,0x242427);
 for(I j=0;j<15;j++){
  fmt(t,L"%ls%ls",heads[j],sortKeys[j]==sortBy?(descending?L" \x2193":L" \x2191"):L"");
  label(column(j)+4,bodyY-24,column(j+1)-column(j)-6,24,t,5,INK,0);
 }
 for(I i=0;i<shownRows&&scroll+i<(I)count;i++)drawRow(view[scroll+i],scroll+i,bodyY+i*rowH);
 for(I j=1;j<=15;j++)box(column(j),bodyY-24,1,bottom-bodyY+21,0,FRAME);
 if(!count)label(10,bodyY+16,width-20,28,L"No matching processes",2,MUTED,1);
 box(width-19,bodyY-24,19,bottom-bodyY+24,0,0x272729);
 if(width<1320){
  box(5,bottom-5,width-24,4,0,FRAME);
  box(5+horizontal*(width-24)/1320,bottom-5,width*(width-24)/1320,4,0,0xaaaab0);
 }
 trackH=shownRows*rowH;
 if(maxScroll()){
  thumbH=maxI(24,trackH*shownRows/(I)count);
  trackTop=bodyY+(trackH-thumbH)*scroll/maxScroll();
  box(width-14,trackTop,5,thumbH,3,0x959598);
 }
 if(!hideLog){
 box(0,bottom,width,26,0,STRIP);
 box(0,bottom,width,1,0,0x939397);
 box(width/2-27,bottom+4,54,2,0,0xaaaaaf);
 label(9,bottom+2,125,24,L"Actions log",2,INK,0);
 label(135,bottom+4,width-275,22,status,5,alarm?RED:MUTED,0);
 if(logPid)fmt(t,L"PID %u   ×",logPid);else fmt(t,L"%d / %d",logCount?logScroll+1:0,logCount);
 label(width-125,bottom,110,26,t,5,MUTED,2);
 I start=bottom+48,area=height-25-bottom-26;
 box(4,bottom+26,width-8,area,0,SURFACE);
 box(4,bottom+26,width-8,22,0,0x242427);
 label(10,bottom+26,88,22,L"Time",5,MUTED,0);
 label(108,bottom+26,85,22,L"Result",5,MUTED,0);
 label(206,bottom+26,220,22,L"Action",5,MUTED,0);
 for(I i=0;i<logRows&&logScroll+i<logCount;i++){
  D id=logIds[logScroll+i];
  Event*e=&history[(id-1)%200];W time[9];copy(time,e->text);
  I y=start+i*22;
  if(id==logSelection)box(4,y,width-23,22,0,0x48484c);
  label(10,y,90,22,time,5,INK,0);
  label(108,y,88,22,e->failed?L"Error":L"Info",5,e->failed?RED:GREEN,0);
  label(206,y,width-231,22,e->text+12,5,INK,0);
 }
 if(!logCount)label(10,start,width-24,22,logPid?L"No rule actions for this instance. Click the PID to clear the filter.":L"No actions recorded this session.",5,MUTED,0);
 box(102,bottom+26,1,area,0,FRAME);box(200,bottom+26,1,area,0,FRAME);
 if(logMax)box(width-14,logTrack,5,logThumb,3,0x959598);
 }
 box(0,height-25,width,25,0,STRIP);
 fmt(t,L"Pulse Balance: %ls  |  Gaming Mode: %ls  |  Games detected: %u  |  Processes balanced: %u  |  %u / %u processes  |  %u visible  |  %u threads  |  %u CPUs  |  %u MB",options.balance?L"Enabled":L"Disabled",gamingCount?L"Active":L"Inactive",detectedCount,balancedCount,count,nr,activeCount,threadCount,ncpu,(D)physicalMB);
 I credit=width>=980?166:0;
 label(8,height-25,width-155-credit,25,t,5,INK,0);
 if(credit)label(width-155-credit,height-25,credit,25,L"Developed by david_k_",5,0xa7a7ac,2);
 label(width-146,height-25,136,25,locked?L"Read only":elevated?L"Administrator":L"Standard",0,locked?RED:elevated?GREEN:MUTED,2);
}
