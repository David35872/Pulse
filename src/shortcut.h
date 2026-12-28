#pragma once
#include "win.h"
static const Guid clsLink={0x00021401,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const Guid iidLink={0x000214f9,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static const Guid iidFile={0x0000010b,0,0,{0xc0,0,0,0,0,0,0,0x46}};
typedef struct Interface {void **v;} Interface;
typedef I (*Query)(Interface*,const Guid*,Interface**);
typedef I (*SetPath)(Interface*,Str);
typedef I (*SetIcon)(Interface*,Str,I);
typedef I (*Save)(Interface*,Str,I);
typedef D (*Release)(Interface*);
static I shortcut(Str file,Str link){
 if(CoInitializeEx(0,2)<0)return 0;
 Interface *s=0,*p=0;I ok=0;
 if(CoCreateInstance(&clsLink,0,1,&iidLink,(H*)&s)>=0){
  if(((SetPath)s->v[20])(s,file)>=0&&((SetIcon)s->v[17])(s,file,0)>=0&&((Query)s->v[0])(s,&iidFile,&p)>=0){
   ok=((Save)p->v[6])(p,link,1)>=0;
   ((Release)p->v[2])(p);
  }
  ((Release)s->v[2])(s);
 }
 CoUninitialize();return ok;
}
