#include <assert.h>
#include <stdio.h>
#include "../src/win.h"
static I width=1200,height=750,hideGpu,hideMemory,collapsed,logHeight=96,hideLog,sortBy,descending;
static I dip(I x){return x;}
static I minI(I x,I y){return x<y?x:y;}
static H window;
static void record(Str msg,I error){}
#define PREFKEY L"Test"
#include "../src/layout.h"
static Layout fake;
I RegGetValueW(H k,Str key,Str name,D flags,D*type,H dst,D*n){
 assert(*n==sizeof fake&&flags==8);*(Layout*)dst=fake;return 0;
}
I SystemParametersInfoW(D a,D b,H r,D f){*(Rect*)r=(Rect){0,0,1280,720};return 1;}
int main(void){
 fake=(Layout){7,1600,900,0,1,1,255,3,7,1,1,0};
 assert(validLayout(&fake));loadLayout();
 assert(width==1280&&height==720&&!maximized&&speed==3&&hideLog&&logHeight==255&&hideGpu&&!hideMemory);
 fake.rate=-1;assert(!validLayout(&fake));fake.rate=4;assert(!validLayout(&fake));
 fake.rate=0;fake.logSize=99999;assert(!validLayout(&fake));
 fake.logSize=70;fake.sort=10;assert(!validLayout(&fake));
 puts("PASS - layout restore, work area, invalid rates, sort and pane bounds");
}
