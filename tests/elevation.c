#include <assert.h>
#include <stdio.h>
#include "../src/win.h"
#include "../src/core.h"
#include "../src/state.h"
#include "../src/controls.h"
static I calls,allow,denials,expectedTray,tokenType;
H GetCurrentProcess(void){return (H)1;}
I OpenProcessToken(H h,D access,H*k){*k=(H)2;return 1;}
I GetTokenInformation(H token,D kind,H dest,D size,D*got){
 assert(kind==18&&size==4);*(D*)dest=tokenType;*got=4;return 1;
}
I CloseHandle(H h){return 1;}
I CoInitializeEx(H p,D d){return 0;}
void CoUninitialize(void){}
D GetLastError(void){return 1223;}
I ShellExecuteExW(H p){
 ShellRun*r=p;calls++;assert(samePath(r->verb,L"runas")&&r->file==exe);
 assert(samePath(r->params,expectedTray?L"--tray --admin-requested":L"--admin-requested"));
 return allow;
}
static void logFail(Str s,I error){assert(error);denials++;}
static I printStub(W*b,U n,Str f,...){*b=0;return 0;}
#define record logFail
#define _snwprintf printStub
#include "../src/elevation.h"
int main(void){
 for(tokenType=1;tokenType<3;tokenType++)assert(!requestAdmin(0,0));
 assert(!requestAdmin(1,1)&&calls==0);
 assert(!requestAdmin(0,0)&&denials==1&&calls==1);
 expectedTray=allow=1;assert(requestAdmin(1,0)&&calls==2);
 puts("PASS - split-token admin launch, tray, no elevation loop and cancelled prompt");
}
