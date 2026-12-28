#pragma once
#include "setlogic.h"
static Mask savedSets[2][10];
static I savedCount[2],maskDirty,updatingMask;
static I originX(void){return (width-790)/2;}
static I originY(void){return (height-408)/2;}
static void syncMask(void){
 if(!maskBox||!editing)return;
 W s[48];U v=selection.bits[page];W hex[17];I j=16;hex[16]=0;
 do{hex[--j]=L"0123456789ABCDEF"[v&15];v>>=4;}while(v);
 fmt(s,L"%d/%ls",page,hex+j);
 updatingMask=1;SetWindowTextW(maskBox,s);updatingMask=0;maskDirty=0;
}
static void positionMask(void){
 if(editing&&maskBox)SetWindowPos(maskBox,0,px(originX()+180),px(originY()+368),px(163),px(19),0x14);
}
static I readMask(void){
 if(!maskDirty||!maskBox)return 1;
 W text[48];GetWindowTextW(maskBox,text,COUNT(text));
 if(!parseHex(text,page,gridCount,selection.bits+page)){
  warn(window,L"Invalid hex mask. Use this page number and only available CPUs. For example, 0/FE selects CPU 1 through 7 on page 0.");
  SetFocus(maskBox);return 0;
 }
 syncMask();repaint();return 1;
}
static void smallButton(I x,I y,I w,I h,Str text,I focus){
 box(x,y,w,h,7,focus?0x9addee:0x858585);box(x+1,y+1,w-2,h-2,6,0x353535);
 label(x,y,w,h,text,5,INK,1);
}
static void checkBox(I x,I y,Str name,I on,I enabled){
 box(x,y+3,13,13,4,enabled?(on?0x62cdf7:0x989898):0x424242);
 if(on&&enabled)label(x,y,13,18,L"\x2713",5,0x15202a,1);
 else box(x+1,y+4,11,11,3,0x242424);
 label(x+16,y,59,18,name,5,enabled?INK:0x888888,0);
}
static void grid(void){
 I x=originX(),y=originY(),kind=editKind==SETS;W buf[160];
 box(x-1,y-1,792,410,9,0x838383);box(x,y,790,408,8,0x373737);
 box(x,y,790,33,0,0x202020);
 fmt(buf,L"Assign %ls   /   %ls   /   %.86ls",kinds[editKind],always?L"Always":L"Current",leaf(work.path));
 label(x+8,y,730,33,buf,0,INK,0);label(x+751,y,38,33,L"\xd7",3,INK,1);
 box(x+8,y+59,143,289,0,0xb6b6b6);box(x+9,y+60,141,287,0,0x373737);
 box(x+14,y+50,98,20,0,0x373737);label(x+17,y+50,95,20,kinds[editKind],5,INK,0);
 box(x+17,y+73,125,233,0,0xb6b6b6);box(x+18,y+74,123,231,0,0x19191b);
 for(I i=0;i<=savedCount[kind];i++){
  const Mask*m=i?&savedSets[kind][i-1]:&selection;
  if(total(m))ranges(buf,m,gridCount);else copy(buf,L"Default");
  if(i==chosenSet+1)box(x+19,y+75+i*20,121,19,0,0x006eaf);
  label(x+21,y+75+i*20,116,19,buf,5,INK,0);
 }
 smallButton(x+17,y+318,22,19,L"+",0);smallButton(x+45,y+318,60,19,L"Clear",0);smallButton(x+112,y+318,22,19,L"-",0);
 checkBox(x+175,y+73,L"ALL",total(&selection)==gridCount,1);
 for(D c=0;c<8;c++)for(D r=0;r<8;r++){
  D ix=slotAt(page,c,r);fmt(buf,L"CPU %u",ix);
  checkBox(x+175+76*c,y+97+20*r,buf,has(&selection,ix),ix<gridCount);
 }
 smallButton(x+569,y+263,63,20,L"0,2,4...",0);
 smallButton(x+641,y+263,63,20,L"Invert",0);
 smallButton(x+713,y+263,63,20,L"Clear",0);
 if(gridCount>64){
  smallButton(x+175,y+263,51,20,L"Back",0);smallButton(x+231,y+263,51,20,L"Next",0);
  fmt(buf,L"Page %d of %u",page+1,(gridCount+63)/64);label(x+294,y+263,180,20,buf,5,INK,0);
 }
 fmt(buf,L"%u of %u selected   /   %ls",total(&selection),gridCount,kind?L"Empty selection restores Windows scheduling.":L"Choose at least one CPU.");
 label(x+175,y+294,590,22,buf,5,MUTED,0);
 label(x+175,y+319,588,21,L"+ saves a selection for this session. Click a saved range to load it.",5,MUTED,0);
 label(x+35,y+363,134,26,L"Affinity bitmask (hex):",5,INK,2);
 box(x+174,y+365,175,24,0,0xaaaaaa);box(x+175,y+366,173,22,0,SOFT);
 smallButton(x+625,y+359,73,32,L"OK",1);smallButton(x+704,y+359,73,32,L"Cancel",0);
}
static void gridClick(I mx,I my){
 I x=mx-originX(),y=my-originY(),kind=editKind==SETS;I*n=savedCount+kind;
 if((x>=751&&x<790&&y>=0&&y<33)||(x>=704&&x<777&&y>=359&&y<391)){stopEdit();return;}
 if(!readMask())return;
 SetFocus(window);
 if(x>=625&&x<698&&y>=359&&y<391){busy=1;finishGrid();busy=0;return;}
 if(x>=175&&x<250&&y>=73&&y<92){
  I all=total(&selection)==gridCount;
  for(D i=0;i<MAXCPU/64;i++)selection.bits[i]=all?0:allowedBits(gridCount,i);
  chosenSet=-1;
 }else if(x>=175&&x<783&&y>=97&&y<257){
  D ix=slotAt(page,(x-175)/76,(y-97)/20);if(ix<gridCount){flip(&selection,ix);chosenSet=-1;}
 }else if(y>=263&&y<283){
  if(x>=175&&x<226&&page>0)page--;
  if(x>=231&&x<282&&(D)(page+1)*64<gridCount)page++;
  if(x>=569&&x<632){for(D i=0;i<MAXCPU/64;i++)selection.bits[i]=allowedBits(gridCount,i)&0x5555555555555555ULL;chosenSet=-1;}
  if(x>=641&&x<704){for(D i=0;i<MAXCPU/64;i++)selection.bits[i]^=allowedBits(gridCount,i);chosenSet=-1;}
  if(x>=713&&x<776){zero(selection);chosenSet=-1;}
 }else if(x>=18&&x<141&&y>=75&&y<75+20*(*n+1)){
  chosenSet=(y-75)/20-1;if(chosenSet>=0)selection=savedSets[kind][chosenSet];
 }else if(y>=318&&y<337){
  if(x>=17&&x<39){
   if(*n>=10)warn(window,L"Ten presets already saved. Remove one to add another.");
   else{chosenSet=*n;savedSets[kind][(*n)++]=selection;}
  }
  if(x>=45&&x<105){*n=0;chosenSet=-1;}
  if(x>=112&&x<134&&chosenSet>=0){(*n)--;for(I i=chosenSet;i<*n;i++)savedSets[kind][i]=savedSets[kind][i+1];chosenSet=-1;}
 }
 syncMask();repaint();
}
