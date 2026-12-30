#pragma once
static Target watched;
static I pinned,panelsReady;
static void propertiesView(I span){
 Row*r=byPid(rows,nr,watched.pid);
 if(!r||!sameInstance(r->pid,r->birth,watched.pid,watched.birth)){
  label(18,18,span-36,36,L"Process ended or unavailable",3,INK,0);return;
 }
 W title[512],v[64],g[64],line[512];
 fmt(title,L"%ls    /    PID %u",r->name,r->pid);
 label(18,8,span-36,32,title,3,INK,0);
 label(18,39,span-36,23,watched.path,0,MUTED,0);
 meterText(v,r->cpu);meterText(g,r->gpu);
 W handles[32]=L"-";if(r->handles)fmt(handles,L"%u",r->handles);
 fmt(line,L"CPU %ls    |    GPU %ls    |    %u threads    |    %ls handles",v,g,r->threads,handles);
 label(18,70,span-36,24,line,2,GREEN,0);
 I job=0;H h=0;Target check=watched;
 D err=acquire(&check,0,&h);
 Str member=(!err&&IsProcessInJob(h,0,&job))?(job?L"Yes":L"No"):L"Unknown";
 if(r->ram)fmt(v,L"%u KiB",(D)(r->ram/1024));else copy(v,L"-");
 fmt(line,L"Working set   %ls     |     In a Windows job   %ls",v,member);
 label(18,96,span-36,23,line,0,INK,0);
 I at=lookup(&db,watched.path);
 label(18,131,150,22,L"Setting",2,MUTED,0);
 label(192,131,(span-195)/2,22,L"Current",2,MUTED,0);
 label((span+195)/2,131,(span-205)/2,22,L"Always",2,MUTED,0);
 for(I i=0;i<NK;i++){
  I y=157+i*26;Mask m={0};D value=0;
  box(16,y,span-32,1,0,FRAME);
  label(18,y,170,26,kinds[i],0,INK,0);
  I ok=!err&&!readSetting(h,i,&value,&m);
  for(I j=0;j<2;j++){
   W text[96]={0};
   D k=j?(at<0?0:db.rule[at].value[i]):value;
   if(!j&&!ok)copy(text,L"Unavailable");
   else if(!k)copy(text,j?L"None":L"System default");
   else if(i==AFF||i==SETS){
    const Mask*bits=!j?&m:i==AFF?&db.rule[at].affinity:&db.rule[at].sets;
    ranges(text,bits,i==AFF?minI(64,(I)ncpu):(I)nsets);
    if(!*text)copy(text,L"Default");
   }else copy(text,labels[i][k-1]);
   label(j?(span+195)/2:192,y,(span-224)/2,26,text,0,j&&k?GREEN:INK,0);
  }
 }
 if(h)CloseHandle(h);
}
static L panelProc(H w,D msg,U a,L b){
 if(msg==2){if(w==widgets){widgets=0;monitorX=-1;}if(w==properties)properties=0;return 0;}
 if(msg==0x200&&w==widgets){graphMouse(w,dip((short)b),dip((short)(b>>16)));return 0;}
 if(msg==0x2a3&&w==widgets){graphMouse(w,-1,-1);return 0;}
 if(msg==0x14)return 1;
 if(msg==0x100&&a==27){DestroyWindow(w);return 0;}
 if(msg==0x201&&w==widgets&&dip((short)(b>>16))>=99){
  if(SetWindowPos(w,(H)(L)(pinned?-2:-1),0,0,0,0,0x13))pinned=!pinned;
  InvalidateRect(w,0,0);return 0;
 }
 if(msg==15||(msg==0x318&&a)){
  Paint ps;Rect r;H dc=msg==15?BeginPaint(w,&ps):(H)a;GetClientRect(w,&r);
  H oldCanvas=canvas;I oldWidth=width;
  canvas=CreateCompatibleDC(dc);H bmp=CreateCompatibleBitmap(dc,r.r,r.b),old=SelectObject(canvas,bmp);
  SetBkMode(canvas,1);width=dip(r.r);
  box(0,0,width+2,dip(r.b)+2,0,SURFACE);
  if(w==widgets){
   drawTrend(monitorX);
   W zone[48]=L"Thermal zone N/A",line[192];
   if(zoneC>=0)fmt(zone,L"Thermal zone %d C",zoneC);
   D fps=bench.data.rolling;
   if(bench.child&&fps&&bench.data.other<=bench.data.count/10&&GetTickCount64()-bench.lastData<2200)
    fmt(line,L"%u.%u FPS   /   %u.%u ms   /   %u spikes   /   %ls",fps/10,fps%10,10000/fps,(100000/fps)%10,bench.data.spikes,zone);
   else fmt(line,L"%ls     /     %ls",bench.child?L"Waiting for frames":L"FPS capture off",zone);
   label(10,99,width-185,25,line,0,GREEN,0);
   label(width-170,99,160,25,pinned?L"Always on top   •   ON":L"Always on top   •   OFF",0,pinned?GREEN:MUTED,2);
  }else if(w==properties)propertiesView(width);
  BitBlt(dc,0,0,r.r,r.b,canvas,0,0,0xcc0020);
  SelectObject(canvas,old);DeleteObject(bmp);DeleteDC(canvas);
  width=oldWidth;canvas=oldCanvas;if(msg==15)EndPaint(w,&ps);return 0;
 }
 return DefWindowProcW(w,msg,a,b);
}
static void openPanel(I graph){
 H *target=graph?&widgets:&properties;
 if(!panelsReady){
  Class c={0};c.size=sizeof c;c.proc=panelProc;c.instance=instance;c.name=L"Pulse.Panel";
  c.cursor=LoadCursorW(0,RES(32512));c.icon=pulseIcon(px(32));c.small=pulseIcon(px(16));
  if(!RegisterClassExW(&c)){failed(L"Cannot register panel",GetLastError());return;}
  panelsReady=1;
 }
 if(!*target){
  H h=CreateWindowExW(0,L"Pulse.Panel",graph?L"Pulse   /   System Monitor":L"Pulse   /   Process Properties",
   0xca0000,(I)0x80000000u,0,px(610),px(graph?173:424),0,0,instance,0);
  if(!h){failed(L"Cannot open panel",GetLastError());return;}
  *target=h;I dark=1;if(DwmSetWindowAttribute(h,20,&dark,4))DwmSetWindowAttribute(h,19,&dark,4);
  if(graph)pinned=0;
 }
 ShowWindow(*target,9);InvalidateRect(*target,0,0);SetForegroundWindow(*target);
}
static void openProperties(const Target*t){
 Target test=*t;H h=0;D code=acquire(&test,0,&h);
 if(code){failed(L"Cannot verify the selected process",code);return;}
 CloseHandle(h);watched=test;openPanel(0);
}
static void openMonitor(void){openPanel(1);}
