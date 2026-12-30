#include <stdio.h>
#include <assert.h>
#include "../src/win.h"
#include "../src/core.h"
typedef struct {D size;H descriptor;I inherit;} Inherit;
static I elevated;
static W folder[512]=L"C:\\User\\Pulse";
static I failed(Str name,D code){(void)name;assert(code);return 0;}
static D last(void){return GetLastError();}
#include "../src/presentmon.h"
extern B*SHA256(const B*,U,B*);
static B blob[PM_SIZE],disk[PM_SIZE];
static D cursor,writes,deletions,denied,badRead,linked,checks,hashError,lastError,locked;
I BCryptOpenAlgorithmProvider(H*h,Str n,Str impl,D f){
 (void)n;(void)impl;(void)f;*h=(H)1;return 0;
}
I BCryptHash(H h,B*k,D len,B*data,D n,B*out,D need){
 assert(h&&!k&&!len&&need==32);checks++;
 if(hashError)return -1;
 return SHA256(data,n,out)?0:-1;
}
I BCryptCloseAlgorithmProvider(H h,D flags){(void)h;(void)flags;return 0;}
I BCryptGenRandom(H h,B*d,D n,D f){(void)h;(void)f;memset(d,1,n);return 0;}
I _snwprintf(W*b,U n,Str format,...){(void)n;(void)format;b[0]='X';b[1]=0;return 1;}
W*lstrcpynW(W*d,Str s,I cap){I i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;return d;}
I lstrlenW(Str s){I n=0;while(s[n])n++;return n;}
H FindResourceW(H a,Str id,Str type){(void)a;assert((U)type==10&&(U)id>=102&&(U)id<=104);return (H)id;}
D SizeofResource(H a,H res){(void)a;return (U)res==102?PM_SIZE:24;}
H LoadResource(H a,H res){(void)a;return res;}
H LockResource(H res){(void)res;return blob;}
I ConvertStringSecurityDescriptorToSecurityDescriptorW(Str s,D ver,H*out,D*size){
 (void)s;(void)ver;(void)size;*out=(H)1;return 1;
}
H LocalFree(H h){(void)h;return 0;}
D GetLastError(void){return lastError;}
void SetLastError(D d){lastError=d;}
I CreateDirectoryW(Str path,H sa){(void)path;assert(!!sa==!!elevated);return 1;}
I RemoveDirectoryW(Str path){(void)path;return 1;}
D GetFileAttributesW(Str p){(void)p;return linked?0x410:locked?0x80:16;}
H CreateFileW(Str p,D access,D share,H sa,D mode,D attrs,H t){
 (void)p;(void)sa;(void)t;
 if(access==128){assert(attrs==0x02200000&&mode==3);return (H)10;}
 if(access==0x40000000){assert(mode==1);if(denied){lastError=5;return BAD;}return (H)11;}
 assert(access==0x80000000&&share==1&&mode==3);cursor=0;locked=1;return (H)12;
}
I CloseHandle(H f){if(f==(H)12)locked=0;return 1;}
I WriteFile(H f,const void*src,D n,D*got,H o){
 (void)o;assert(f==(H)11);writes++;if(n==PM_SIZE)memcpy(disk,src,n);*got=n;return 1;
}
I FlushFileBuffers(H f){(void)f;return 1;}
I DeleteFileW(Str file){(void)file;assert(!locked);deletions++;return 1;}
D GetFileSize(H f,D*hi){assert(f==(H)12);*hi=0;return PM_SIZE;}
I ReadFile(H f,H buf,D n,D*got,H o){
 (void)o;assert(f==(H)12&&cursor+n<=PM_SIZE);memcpy(buf,disk+cursor,n);cursor+=n;
 if(badRead&&cursor==PM_SIZE)((B*)buf)[n-1]^=1;
 *got=n;return 1;
}
int main(void){
 FILE*f=fopen("assets/PresentMon-2.6.1-x64.exe","rb");assert(f&&fread(blob,1,PM_SIZE,f)==PM_SIZE);fclose(f);
 assert(!pmValid(blob,PM_SIZE-1));
 blob[15]^=1;assert(!ensureMonitor()&&!writes&&!monitorLock);blob[15]^=1;
 hashError=1;assert(!ensureMonitor()&&!writes);hashError=0;
 linked=1;assert(!ensureMonitor()&&!writes);linked=0;
 denied=1;assert(!ensureMonitor()&&!writes);denied=0;
 badRead=1;assert(!ensureMonitor()&&!locked&&!presentMon[0]&&deletions==3);badRead=0;
 for(elevated=0;elevated<=1;elevated++){
  D start=checks;
  assert(ensureMonitor()&&locked&&presentMon[0]&&pmWritten==3);
  assert(ensureMonitor()&&checks==start+1);
  forgetMonitor();assert(!locked&&!pmBaseLock&&!pmDirectoryLock&&!presentMon[0]&&!pmWritten);
 }
 assert(writes==9&&deletions==9);
 return 0;
}
