#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>
typedef unsigned int D;
typedef int I;
typedef unsigned char B;
typedef unsigned long long U;
typedef wchar_t W;
typedef const W *Str;
#include "../src/core.h"
#include "../src/setlogic.h"
static Store s,damaged;
static void path(Rule*r,Str name){
 D i=0;do{r->path[i]=name[i];}while(name[i++]);
}
int main(void){
 assert(sizeof(W)==2&&sizeof(Rule)==3112);
 assert(!executablePath(L"C:\\folder\\..\\app.exe"));
 assert(!executablePath(L"C:\\folder\\app.exe:stream"));
 assert(!executablePath(L"C:\\a\"b.exe"));
 assert(!executablePath(L"\\\\.\\Device"));
 assert(executablePath(L"C:\\A B\\app.exe"));
 seal(&s);assert(used(&s)==16&&validStore(&s,used(&s)));
 Rule a={0},b={0};
 path(&a,L"C:\\Games\\app.exe");path(&b,L"D:\\Apps\\app.exe");
 a.value[CPU]=3;b.value[ECO]=2;
 assert(update(&s,&a)&&update(&s,&b)&&s.count==2);
 assert(lookup(&s,a.path)==0&&lookup(&s,b.path)==1);
 assert(lookup(&s,L"C:\\Games\\App.exe")==-1);
 assert(lookup(&s,L"C:\\Other\\app.exe")==-1);
 a.value[CPU]=4;assert(update(&s,&a)&&s.count==2&&s.rule[0].value[CPU]==4);
 a.value[CPU]=0;assert(update(&s,&a)&&s.count==1&&lookup(&s,b.path)==0);
 assert(sameInstance(4,77,4,77)&&!sameInstance(4,77,4,78)&&!sameInstance(4,0,4,0)&&!sameInstance(4,77,8,77));
 assert(!validStore(&s,used(&s)-1)&&!validStore(&s,used(&s)+1));
 damaged=s;damaged.rule[0].value[CPU]=1;assert(!validStore(&damaged,used(&damaged)));
 damaged=s;damaged.count=MAXRULE+1;assert(!validStore(&damaged,sizeof damaged));
 damaged=s;damaged.rule[0].value[MEM]=6;seal(&damaged);assert(!validStore(&damaged,used(&damaged)));
 damaged=s;damaged.rule[0].path[PATHLEN-1]=1;seal(&damaged);assert(!validStore(&damaged,used(&damaged)));
 damaged=s;damaged.rule[0].value[AFF]=1;seal(&damaged);assert(!validStore(&damaged,used(&damaged)));
 damaged=s;damaged.count=2;damaged.rule[1]=s.rule[0];seal(&damaged);assert(!validStore(&damaged,used(&damaged)));
 Mask m={0};for(D i=0;i<MAXCPU;i++)flip(&m,i);
 assert(total(&m)==MAXCPU&&has(&m,0)&&has(&m,63)&&has(&m,64)&&has(&m,4095)&&!has(&m,4096));
 for(D i=0;i<MAXCPU;i+=2)flip(&m,i);
 assert(!has(&m,0)&&has(&m,1)&&total(&m)==2048);
 W text[256];
 assert(gpuString(L"AutoHDREnable=1;GpuPreference=2;VRR=1;",2,text,256));
 assert(samePath(text,L"AutoHDREnable=1;VRR=1;GpuPreference=1;"));
 assert(gpuString(L"gpupreference=1;GpuPreference=2;",0,text,256)&&!*text);
 assert(gpuString(L"Other=4",1,text,256)&&samePath(text,L"Other=4;GpuPreference=0;"));
 assert(gpuString(L"",3,text,256)&&samePath(text,L"GpuPreference=2;"));
 for(int mode=0;mode<=3;mode++){
  assert(gpuString(L"VRR=1;GpuPreference=0;",mode,text,256));
  assert(gpuChoice(text)==mode);
 }
 assert(gpuChoice(L"gpupreference=2;")==3);
 assert(gpuChoice(L"GpuPreference=1;GpuPreference=2;")==-1);
 assert(gpuChoice(L"GpuPreference=7;")==-1);
 assert(!gpuString(L"",4,text,256)&&!gpuString(L"OtherSetting=1",1,text,21));
 damaged=s;damaged.rule[0].value[AFF]=1;damaged.rule[0].affLayout=4;
 flip(&damaged.rule[0].affinity,7);seal(&damaged);
 assert(!validStore(&damaged,used(&damaged)));
 assert(validStore(&s,used(&s)));
 damaged=s;damaged.rule[0].path[0]=L'X';damaged.rule[0].path[1]=0;seal(&damaged);
 assert(!validStore(&damaged,used(&damaged)));
 U v=0;
 assert(parseHex(L"0/FE",0,8,&v)&&v==254);
 assert(!parseHex(L"0/100",0,8,&v)&&v==254);
 assert(parseHex(L"0x55",0,8,&v)&&v==85);
 assert(parseHex(L"1/ff",1,72,&v)&&v==255);
 assert(!parseHex(L"0/ff",1,72,&v));
 assert(!parseHex(L"1/100",1,72,&v));
 assert(parseHex(L"FFFFFFFFFFFFFFFF",0,64,&v)&&v==~(U)0);
 assert(!parseHex(L"10000000000000000",0,64,&v));
 assert(!parseHex(L"0/xyz",0,64,&v));
 assert(!parseHex(L"0/",0,64,&v));
 assert(slotAt(0,1,0)==8&&slotAt(0,0,7)==7&&slotAt(1,7,7)==127);
 for(D n=1;n<=4096;n++){
  Mask slots={0};
  for(D block=0;block<64;block++)slots.bits[block]=allowedBits(n,block);
  assert(total(&slots)==n&&has(&slots,n-1)&&!has(&slots,n));
 }
 puts("PASS - CPU Sets mask parsing, column order and slot counts 1 to 4096");
 puts("PASS - rule validation, paths, lifecycle, PID reuse, CPU masks and GPU tokens");
 return 0;
}
