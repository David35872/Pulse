#include "win.h"
#include "core.h"
#include "state.h"
#include "controls.h"
#define PULSE_ENGINE
#include "monitor.h"
#include "system.h"
static H instance,search,maskBox;
static H pulseIcon(I size){
 H icon=LoadImageW(instance,RES(1),1,size,size,0x8000);
 return icon?icon:LoadIconW(instance,RES(1));
}
static I scroll,selected=-1;
static U selBirth;
#include "policy.h"
#include "engine.h"
#include "actions.h"
#include "ui.h"
#include "layout.h"
#define CLASSNAME L"Pulse.ProcessManager.Main.1"
static Tray tray;
static I inTray,ready;
static D taskbar;
static void notifyGame(Str text){
 if(!inTray)return;
 Tray n=tray;n.flags=16;n.infoflags=1;copy(n.title,L"Pulse");copy(n.info,text);
 if(!Shell_NotifyIconW(1,&n))record(L"Tray notification unavailable.",1);
}
static void resize(void){
 Rect r;GetClientRect(window,&r);if(!r.r||!r.b)return;
 width=dip(r.r);height=dip(r.b);positionMask();
 if(search)SetWindowPos(search,0,px(width-111),px(toolbarY()+7),px(103),px(18),0x14);
 clamp();repaint();
}
static void switchTo(I pageIndex){
 if(editing||busy||pageIndex<0||pageIndex>1)return;
 tab=pageIndex;scroll=0;hover=-1;
 ShowWindow(search,tab<2);SetFocus(window);
 rebuild();clamp();repaint();
}
static void show(void){
 if(!ready)return;
 ShowWindow(window,IsIconic(window)?9:(!IsWindowVisible(window)&&maximized?3:5));SetForegroundWindow(window);refresh();repaint();
}
static void installTray(void){
 zero(tray);tray.size=sizeof tray;tray.window=window;tray.id=IDTRAY;
 tray.flags=7;tray.message=WMTRAY;tray.icon=pulseIcon(px(16));
 if(!tray.icon)tray.icon=LoadIconW(0,RES(32512));
 copy(tray.tip,L"Pulse");
 inTray=Shell_NotifyIconW(0,&tray);
 if(!inTray)inTray=Shell_NotifyIconW(1,&tray);
}
#include "benchmark.h"
#include "library.h"
#include "panels.h"
static U lastTimer;
#include "shortcut.h"
#include "updater.h"
#include "top.h"
#include "elevation.h"
static I barAt(I x,I y){if(y>=0&&y<23)for(I j=0;j<7;j++)if(x>=menuX[j]&&x<menuX[j+1])return j;return -1;}
static I rowAt(I y){
 if(y<bodyY||y>=bodyY+shownRows*rowH)return -1;
 I i=scroll+(y-bodyY)/rowH;return i<(I)count?i:-1;
}
static void click(I x,I y,I right){
 if(busy||!ready||painting)return;
 if(editing){if(!right)gridClick(x,y);return;}
 I sel=barAt(x,y);if(sel>=0&&!right){topMenu(sel);return;}
 if(tab<2&&!right&&y>=toolbarY()&&y<toolbarY()+31){
  for(I i=0;i<2;i++)if(x>=tx[i]&&x<tx[i+1]){switchTo(i);return;}
  if(x>=width-150)SetFocus(search);
  else if(x>=width-250){collapsed=!collapsed;resize();}
  else if(x>=width-326){frozen=!frozen;repaint();}
  return;
 }
 if(tab<2&&!hideLog&&y>=logTop()){
  if(right||y>=height-25)return;
  SetFocus(window);layoutLog();
  I offset=y-logTop();
  if(logPid&&x>=width-125&&splitter(y)){filterLog(0,0);repaint();return;}
  if(splitter(y)){
   drag=2;dragOffset=offset;hover=-1;SetCapture(window);SetCursor(LoadCursorW(0,RES(32645)));
  }else if(offset>=48&&x>=width-22&&logMax){
   if(y>=logTrack&&y<logTrack+logThumb){drag=3;dragOffset=y-logTrack;SetCapture(window);}
   else logScroll+=y<logTrack?-logRows:logRows;
  }else if(offset>=48){
   I row=(offset-48)/22,idx=logScroll+row;
   logSelection=row<logRows&&idx<logCount?logIds[idx]:0;
  }
  layoutLog();repaint();return;
 }
 SetFocus(window);
 if(tab<2&&!right&&y>=bodyY-24&&y<bodyY)for(I j=0;j<15;j++)if(x>=column(j)&&x<column(j+1)){
  I key=sortKeys[j];if(key<0)return;
  descending=sortBy==key?!descending:key>=2;sortBy=key;scroll=0;rebuild();repaint();return;
 }
 if(!right&&x>=width-25&&maxScroll()&&y>=bodyY&&y<bodyY+trackH){
  if(y>=trackTop&&y<trackTop+thumbH){
   drag=1;dragOffset=y-trackTop;SetCapture(window);
  }else scroll+=y<trackTop?-shownRows:shownRows;
  clamp();repaint();return;
 }
 I ix=rowAt(y);if(ix<0||x<4||x>width-19)return;
 if(tab<2){selected=view[ix]->pid;selBirth=view[ix]->birth;}
 if(right)context(ix,-1);
 repaint();
}
static L procedure(H w,D m,U a,L b){
 I x=dip((short)b),y=dip((short)(b>>16));
 if(taskbar&&m==taskbar){installTray();return 0;}
 switch(m){
 case 0x2b:case 0x2c:if(menuMessage(m,b))return 1;break;
 case 0x24:{Point*lim=(Point*)b;lim[3].x=px(864);lim[3].y=px(638);return 0;}
 case 0x2e0:{
  dpi=(I)(a&65535);makeFonts();
  SendMessageW(w,0x80,0,(L)pulseIcon(px(16)));SendMessageW(w,0x80,1,(L)pulseIcon(px(32)));Rect*r=(Rect*)b;
  SetWindowPos(w,0,r->l,r->t,r->r-r->l,r->b-r->t,0x14);resize();return 0;}
 case 5:if(window&&a!=1){resize();if(ready&&!busy&&!painting)refresh();}return 0;
 case 0x14:return 1;
 case 0x0f:if(window){paint(0);return 0;}break;
 case 0x318:if(window&&a&&ready&&!painting)paint((H)a);return 0;
 case 0x133:SetTextColor((H)a,rgb(INK));SetBkColor((H)a,rgb(SOFT));return (L)editBrush;
 case 0x111:
  if(maskBox&&(H)b==maskBox&&(a>>16)==0x300&&!updatingMask){maskDirty=1;chosenSet=-1;return 0;}
  if(search&&(H)b==search&&(a>>16)==0x300){
   GetWindowTextW(search,filter,COUNT(filter));scroll=0;rebuild();repaint();
  }return 0;
 case 0x113:{
  if(a==11){captureTick();return 0;}
  if(updateTick())return 0;
  static U due;
  U tick=GetTickCount64();
  if(!due)due=tick+60000;
  if(tick>=due&&!busy&&!editing&&!bench.child&&!updateProcess&&(options.detect&AUTO_UPDATE)){
   due=tick+86400000;startCheck(1);
  }
  U now=GetTickCount64();
  uiResponse=lastTimer?responsiveness(now-lastTimer,intervals[speed]):-1;
  lastTimer=now;
  if(!inTray)installTray();
  if(ready&&!painting)refresh();
  return 0;
 }
 case 0x20:
  if(!editing&&tab<2&&(H)a==w&&(b&65535)==1){
   Point pt;
   if(GetCursorPos(&pt)&&ScreenToClient(w,&pt)&&splitter(dip(pt.y))){
    SetCursor(LoadCursorW(0,RES(32645)));return 1;
   }
  }
  break;
 case 0x2a3:graphMouse(w,-1,-1);barHover=-1;hover=-1;repaint();return 0;
 case 0x200:
  graphMouse(w,x,!drag&&!editing&&tab<2&&!collapsed?y-23:-1);
  if(drag==2){
   logHeight=boundedLog(height-25-y+dragOffset);clamp();repaint();return 0;
  }
  if(drag==3){
   I range=logRows*22-logThumb;
   if(range>0)logScroll=(y-logTop()-48-dragOffset)*logMax/range;
   layoutLog();repaint();return 0;
  }
  if(barHover!=barAt(x,y)){barHover=barAt(x,y);repaint();}
  if(drag&&maxScroll()&&trackH>thumbH){scroll=(y-bodyY-dragOffset)*maxScroll()/(trackH-thumbH);clamp();repaint();}
  else if(!editing&&tab<3&&hover!=rowAt(y)){hover=rowAt(y);repaint();}
  return 0;
 case 0x203:if(!editing&&!busy&&tab<2&&!collapsed&&y>=23&&y<toolbarY())openMonitor();else click(x,y,0);return 0;
 case 0x201:click(x,y,0);return 0;
 case 0x202:if(drag){drag=0;ReleaseCapture();}return 0;
 case 0x215:drag=0;return 0;
 case 0x204:
  if(!editing&&tab<2&&rowAt(y)>=0){
   Row*target=view[rowAt(y)];selected=(I)target->pid;selBirth=target->birth;repaint();
  }
  return 0;
 case 0x205:
  if(!editing&&tab<2&&rowAt(y)>=0){
   Row*target=view[rowAt(y)];
   if((I)target->pid!=selected||target->birth!=selBirth){
    record(L"Process order changed. Right-click again to confirm your target.",1);return 0;
   }
  }
  click(x,y,1);return 0;
 case 0x20e:case 0x20a:
  if(tab<2&&!editing&&m==0x20a){
   Point pt={(short)b,(short)(b>>16)};
   if(ScreenToClient(w,&pt)&&dip(pt.y)>=logTop()&&dip(pt.y)<height-25){
    logScroll+=(short)(a>>16)>0?-3:3;layoutLog();repaint();return 0;
   }
  }
  if(tab<2&&!editing&&(m==0x20e||(a&4))){
   horizontal+=((short)(a>>16)>0?1:-1)*(m==0x20e?96:-96);clamp();repaint();return 0;
  }
  if(!editing&&tab<3){scroll+=((short)(a>>16)>0?-3:3);clamp();repaint();}
  return 0;
 case 0x100:
  if(a==27){if(editing)stopEdit();else SetWindowTextW(search,L"");}
  if(editing||tab>=3)return 0;
  if(a==13&&tab<2&&!busy){
   for(D i=0;i<count;i++)if(sameInstance(view[i]->pid,view[i]->birth,(D)selected,selBirth)){
    Target t={view[i]->pid,view[i]->birth,{0}};openProperties(&t);break;
   }
   return 0;
  }
  if(a==37)horizontal-=96;
  if(a==39)horizontal+=96;
  if(a==38)scroll--;
  if(a==40)scroll++;
  if(a==33)scroll-=shownRows;
  if(a==34)scroll+=shownRows;
  if(a==36)scroll=0;
  if(a==35)scroll=maxScroll();
  if(a==191&&tab<2)SetFocus(search);
  clamp();repaint();return 0;
 case WMTRAY:
  if(b==0x202||b==0x203)show();
  if(b==0x205&&!busy){
   busy=1;
   H menuRoot=menu();item(menuRoot,1,L"Open Pulse",0,0);divider(menuRoot);item(menuRoot,2,L"Exit",0,0);
   I id=popup(menuRoot);busy=0;if(id==1)show();if(id==2)DestroyWindow(w);
  }return 0;
 case 0x8052:show();return 0;
 case 0x10:
  if(editing){stopEdit();return 0;}
  saveLayout();
  if(inTray)ShowWindow(w,0);
  else if(ask(w,L"System tray unavailable. Exit Pulse?"))DestroyWindow(w);
  return 0;
 case 0x11:if(ready)saveLayout();return 1;
 case 0x16:if(a&&ready){cancelCapture();automate(GetTickCount64(),1);}return 0;
 case 2:if(ready){cancelCapture();forgetMonitor();saveLayout();automate(GetTickCount64(),1);}ready=0;if(widgets)DestroyWindow(widgets);if(properties)DestroyWindow(properties);KillTimer(w,1);Shell_NotifyIconW(2,&tray);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(w,m,a,b);
}
#ifdef PULSE_GNU
__attribute__((noinline))
#endif
static I run(void){
 SetDefaultDllDirectories(0x800);
 instance=GetModuleHandleW(0);
 D len=GetModuleFileNameW(0,exe,COUNT(exe));if(!len||len>=COUNT(exe))return 1;
 I argc=0;W**argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(argv&&argc>=2&&!lstrcmpW(argv[1],L"--io-once")){
  D code=runIOOnce(argc,argv);LocalFree(argv);return (I)code;
 }
 I silent=argv&&argc>1&&!lstrcmpW(argv[1],L"--tray");
 I expected=silent?2:1;
 I retried=argv&&argc==expected+1&&!lstrcmpW(argv[expected],L"--admin-requested");
 if(!argv||(argc!=expected&&!retried)){if(argv)LocalFree(argv);return 87;}
 LocalFree(argv);
 if(!FindWindowW(CLASSNAME,0)&&requestAdmin(silent,retried))return 0;
 H mutex=CreateMutexW(0,0,L"Local\\Pulse.ProcessManager.1");
 if(!mutex||GetLastError()==183){
  if(silent)return 0;
  H old=FindWindowW(CLASSNAME,0);
  if(old){
   D pid=0;GetWindowThreadProcessId(old,&pid);
   if(pid){
    AllowSetForegroundWindow(pid);
    H proc=OpenProcess(0x1000,0,pid);
    if(proc){
     W path[PATHLEN];D cap=COUNT(path);
     if(QueryFullProcessImageNameW(proc,0,path,&cap)&&lstrcmpiW(path,exe)){
      CloseHandle(proc);
      warn(0,L"Another copy of Pulse is running. Choose Exit in the tray, then launch this Pulse.exe again to use the new version.");
      return 0;
     }
     CloseHandle(proc);
    }
   }
  }
  if(!old||!PostMessageW(old,0x8052,0,0))warn(0,L"Pulse may already be running with different permissions. Check the tray.");
  return 0;
 }
 I (*aware)(H);PROC(aware,GetModuleHandleW(L"user32.dll"),SetProcessDpiAwarenessContext);
 if(!aware||!aware((H)(L)-4))SetProcessDPIAware();
 H dc=GetDC(0);dpi=GetDeviceCaps(dc,88);ReleaseDC(0,dc);if(dpi<72)dpi=96;
 loadLayout();GetLocaleInfoW(0x400,14,decimalMark,5);hardware();makeFonts();editBrush=CreateSolidBrush(rgb(SOFT));
 Class c={0};c.style=8;c.size=sizeof c;c.proc=procedure;c.instance=instance;c.name=CLASSNAME;
 c.cursor=LoadCursorW(0,RES(32512));c.icon=pulseIcon(px(32));c.small=pulseIcon(px(16));
 if(!RegisterClassExW(&c))return 1;
 window=CreateWindowExW(0,CLASSNAME,L"Pulse",0x02cf0000,(I)0x80000000u,0,px(width),px(height),0,0,instance,0);
 if(!window){warn(0,L"Unable to create the main window.");return 1;}
 I dark=1;if(DwmSetWindowAttribute(window,20,&dark,4))DwmSetWindowAttribute(window,19,&dark,4);
 search=CreateWindowExW(0,L"EDIT",L"",0x50000080u,0,0,0,0,window,(H)10,instance,0);
 maskBox=CreateWindowExW(0,L"EDIT",L"",0x40000080u,0,0,0,0,window,(H)11,instance,0);
 if(!maskBox){warn(window,L"Could not create the CPU mask editor.");return 1;}
 SendMessageW(maskBox,0x30,(U)fonts[0],1);SendMessageW(maskBox,0xc5,40,0);
 if(!search){warn(window,L"Search control unavailable.");return 1;}
 SendMessageW(search,0x30,(U)fonts[1],1);SendMessageW(search,0xc5,127,0);
 resize();taskbar=RegisterWindowMessageW(L"TaskbarCreated");
 if(!initStorage()){warn(window,L"Cannot open the local settings directory.");return 1;}
 loadOptions();installTray();ready=1;
 if(!SetTimer(window,1,intervals[speed],0)){warn(window,L"Cannot start monitoring.");DestroyWindow(window);return 1;}
 if(!silent)onboarding();
 if(!silent||!inTray)ShowWindow(window,maximized?3:5);
 refresh();
 Msg msg;
 while(GetMessageW(&msg,0,0,0)>0){
  if(editing&&msg.msg==0x100&&(msg.w==13||msg.w==27)){
   if(msg.w==27)stopEdit();else if(readMask()){busy=1;finishGrid();busy=0;}
   continue;
  }
  if(msg.msg==0x100&&msg.window==search&&msg.w==27){SetWindowTextW(search,L"");SetFocus(window);continue;}
  if(msg.msg==0x100&&msg.w=='F'&&GetKeyState(17)<0&&tab<2&&!editing){SetFocus(search);SendMessageW(search,0xb1,0,-1);continue;}
  TranslateMessage(&msg);DispatchMessageW(&msg);
 }
 CloseHandle(mutex);return 0;
}
#ifdef _MSC_VER
int WinMain(H a,H b,char*c,I d){(void)a;(void)b;(void)c;(void)d;return run();}
#else
ENTRY(run)
#endif
