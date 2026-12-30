#pragma once
typedef struct MenuText {struct MenuText*next;W name[320];I branch;H icon;} MenuText;
static MenuText*menuHead;
static H menuBrush;
static I px(I);
static D rgb(D);
static H fonts[6],canvas,editBrush;
static H menu(void){
 H m=CreatePopupMenu();
 if(!menuBrush)menuBrush=CreateSolidBrush(rgb(0x303033));
 struct {D size,mask,style,max;H brush;D help;U data;} mi={0};
 mi.size=sizeof mi;mi.mask=2;mi.brush=menuBrush;SetMenuInfo(m,&mi);return m;
}
static void appendDark(H m,U id,Str text,D flags){
 MenuText*t=calloc(1,sizeof *t);
 if(!t){AppendMenuW(m,flags,id,text);return;}
 t->next=menuHead;menuHead=t;t->branch=!!(flags&16);copy(t->name,text);
 AppendMenuW(m,flags|256,id,(Str)t);
}
static void item(H m,I id,Str text,I checked,I disabled){
 appendDark(m,id,text,(checked?8:0)|(disabled?3:0));
}
static void divider(H m){appendDark(m,0,L"",3);}
static void sub(H m,H child,Str name){appendDark(m,(U)child,name,16);}
static I menuMessage(D msg,L param){
 if(!param)return 0;
 if(msg==0x2c){
  struct {D type,id,cmd,w,h;MenuText*t;}*e=(void*)param;
  if(e->type!=1||!e->t)return 0;
  I len=lstrlenW(e->t->name);
  e->h=px(len?24:7);e->w=px(len>39?352:len<13?145:len*8+40);return 1;
 }
 struct {D type,id,cmd,action,state;H window,dc;Rect r;MenuText*t;}*e=(void*)param;
 if(e->type!=1||!e->t)return 0;
 H dc=e->dc;Rect r=e->r;
 H brush=GetStockObject(18);
 D old=SetDCBrushColor(dc,rgb(e->state&1?0x505054:0x303033));
 FillRect(dc,&r,brush);
 if(!e->t->name[0]){
  r.t=(r.t+r.b)/2;r.b=r.t+1;r.l+=px(8);r.r-=px(8);
  SetDCBrushColor(dc,rgb(0x535358));FillRect(dc,&r,brush);
 }else{
  H font=SelectObject(dc,fonts[0]);I mode=SetBkMode(dc,1);
  D color=SetTextColor(dc,rgb(e->state&6?0xa9a9ae:0xf5f5f6));
  if(e->t->icon)DrawIconEx(dc,r.l+px(6),r.t+px(4),e->t->icon,px(16),px(16),0,0,3);
  if(e->state&8){Rect mark=r;mark.l+=px(8);DrawTextW(dc,L"\x2713",1,&mark,0x24);}
  r.l+=px(29);r.r-=px(22);
  DrawTextW(dc,e->t->name,-1,&r,0x8824);
  if(e->t->branch){r=e->r;r.r-=px(13);DrawTextW(dc,L"\x203a",1,&r,0x26);}
  SetTextColor(dc,color);SetBkMode(dc,mode);SelectObject(dc,font);
 }
 SetDCBrushColor(dc,old);return 1;
}
static I popupAt(H m,Point pt){
 SetForegroundWindow(window);
 I id=TrackPopupMenu(m,0x102,pt.x,pt.y,0,window,0);
 DestroyMenu(m);while(menuHead){MenuText*t=menuHead;menuHead=t->next;if(t->icon)DestroyIcon(t->icon);free(t);}
 PostMessageW(window,0,0,0);return id;
}
static I popup(H m){Point pt;GetCursorPos(&pt);return popupAt(m,pt);}
