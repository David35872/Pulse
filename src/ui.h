#pragma once
#define BG 0x212123
#define PANEL 0x19191b
#define LINE 0x49494c
#define SOFT 0x2b2b2e
#define INK 0xf4f4f4
#define MUTED 0xc5c5c8
#define ACCENT 0x91db64
#define TEAL 0x3c4939
#define BLUE 0x9abaff
#define RED 0xff9a94
static I width=1200,height=750,dpi=96,hover=-1,drag,dragOffset;
static I shownRows;
static const Str tabs[]={L"All Process",L"Active Process"};
static I tx[]={5,149,315};
static D rgb(D color){return ((color&255)<<16)|(color&0xff00)|((color>>16)&255);}
static I px(I v){return (v*dpi+48)/96;}
static I dip(I v){return (v*96+dpi/2)/dpi;}
static I maxI(I x,I y){return x>y?x:y;}
static I minI(I x,I y){return x<y?x:y;}
static void makeFonts(void){
 I sizes[]={13,14,14,17,24,12};
 for(I j=0;j<6;j++){
  H old=fonts[j];fonts[j]=CreateFontW(-px(sizes[j]),0,0,0,j>=2&&j<=4?600:400,0,0,0,1,0,0,5,0,L"Segoe UI");
  if(search&&j==1)SendMessageW(search,0x30,(U)fonts[j],1);
  if(maskBox&&j==0)SendMessageW(maskBox,0x30,(U)fonts[j],1);
  if(old)DeleteObject(old);
 }
}
static void box(I x,I y,I w,I h,I rad,D color){
 H brush=GetStockObject(18);SetDCBrushColor(canvas,rgb(color));
 if(!rad){Rect r={px(x),px(y),px(x+w),px(y+h)};FillRect(canvas,&r,brush);}
 else{SelectObject(canvas,brush);SelectObject(canvas,GetStockObject(8));
  RoundRect(canvas,px(x),px(y),px(x+w),px(y+h),px(rad),px(rad));}
}
static void label(I x,I y,I w,I h,Str text,I font,D color,I align){
 Rect r={px(x),px(y),px(x+w),px(y+h)};
 SelectObject(canvas,fonts[font]);SetTextColor(canvas,rgb(color));
 DrawTextW(canvas,text,-1,&r,0x8824|align);
}
static void showHardware(void){
 struct {D size,load;U total,available,page,pageFree,vm,vmFree,extended;} memory={0};
 memory.size=sizeof memory;
 W text[4096],line[320];
 fmt(text,L"%ls\n%u logical processors, %u processor groups\n%u CPU Set IDs detected",cpuName,ncpu,groups,nsets);
 I hybrid=0;for(D j=1;j<nsets;j++)if(cores[j].eff!=cores[0].eff)hybrid=1;
 if(hybrid)lstrcpynW(text+lstrlenW(text),L"\nHybrid topology (multiple CPU efficiency classes)",100);
 if(GlobalMemoryStatusEx(&memory)){
  fmt(line,L"\n%u MB physical memory (%u MB available)",(D)(memory.total/1048576),(D)(memory.available/1048576));
  lstrcpynW(text+lstrlenW(text),line,320);
 }
 Display display={0};display.size=sizeof display;
 for(D i=0;lstrlenW(text)<3750&&EnumDisplayDevicesW(0,i,&display,0);i++){
  if(display.d.flags&8)continue;
  fmt(line,L"\n\n%ls\n%ls%ls",display.d.label,display.d.name,(display.d.flags&4)?L"  (primary)":L"");
  lstrcpynW(text+lstrlenW(text),line,320);
 }
 MessageBoxW(window,text,L"CPU, memory and Windows display devices",64);
}
static I bodyY=174,rowH=40;
static I trackTop,thumbH,trackH;
static I maxScroll(void){return maxI(0,(I)count-shownRows);}
static I horizontal,collapsed;
#include "logpane.h"
static void clamp(void){
 horizontal=minI(maxI(0,horizontal),maxI(0,1320-width));
 bodyY=collapsed?83:179;rowH=20;
 layoutLog();
 shownRows=maxI(1,((logTop()-6)-bodyY)/rowH);scroll=minI(maxI(scroll,0),maxScroll());}
#include "classic.h"
#include "assign.h"
static const I menuX[]={3,49,86,132,195,244,311,357};
static const Str menuNames[]={L"Main",L"File",L"View",L"Options",L"Tools",L"Updates",L"Help"};
static I barHover=-1;
static void drawBar(void){
 box(0,0,width,23,0,0x222224);
 for(I i=0;i<7;i++){
  if(i==barHover)box(menuX[i],0,menuX[i+1]-menuX[i],22,0,0x505054);
  label(menuX[i],0,menuX[i+1]-menuX[i],22,menuNames[i],0,INK,1);
 }
 box(0,22,width,1,0,0x737375);
 DrawIconEx(canvas,px(width-71),px(3),pulseIcon(px(16)),px(16),px(16),0,0,3);
 label(width-52,0,42,22,L"Pulse",2,INK,2);
}
static I painting;
static void paint(H output){
 painting=1;
 Paint ps;H dc=output?output:BeginPaint(window,&ps);Rect rect;GetClientRect(window,&rect);
 if(rect.r>0&&rect.b>0){
  canvas=CreateCompatibleDC(dc);H bmp=CreateCompatibleBitmap(dc,rect.r,rect.b);
  H old=SelectObject(canvas,bmp);SetBkMode(canvas,1);
  box(0,0,width+2,height+2,0,BG);
  consoleView();drawBar();if(editing)grid();
  BitBlt(dc,0,0,rect.r,rect.b,canvas,0,0,0x00cc0020);
  SelectObject(canvas,old);DeleteObject(bmp);DeleteDC(canvas);
 }
 if(!output)EndPaint(window,&ps);
 painting=0;
}
