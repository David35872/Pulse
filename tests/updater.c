#include <assert.h>
#include "../src/win.h"
static I busy,editing,painting,signals,closed,errors,started,exited,deny;
static D myPid=15,code;
static H window=(H)4;
static void record(Str msg,I error){errors+=error;}
#include "../src/updater.h"
I _snwprintf(W*b,U n,Str f,...){b[0]=0;return 0;}
I MessageBoxW(H wnd,Str text,Str title,D flags){errors++;return 1;}
D GetSystemDirectoryW(W*p,D n){p[0]=0;return 1;}
U GetTickCount64(void){return 9;}
void SetLastError(D n){}
D GetLastError(void){return 0;}
H CreateEventW(H a,I b,I c,Str s){return (H)1;}
I CreateProcessW(Str file,W*cmd,H a,H b,I inherit,D flags,H env,Str dir,H si,H pi){
 assert(!inherit&&*(D*)si==104);
 if(deny)return 0;
 H handles[]={(H)2,(H)3};memcpy(pi,handles,sizeof handles);started++;return 1;
}
I GetExitCodeProcess(H h,D*out){*out=code;return 1;}
I CloseHandle(H h){return 1;}
D WaitForSingleObject(H h,D t){assert(!t);return (h==(H)1?signals:exited)?0:258;}
I DestroyWindow(H w){assert(w==window);closed++;return 1;}
int main(void){
 assert(COUNT(updateScript)<11000);
 deny=1;checkUpdates();assert(errors==1&&!updateProcess&&!updateReady);
 deny=0;checkUpdates();checkUpdates();assert(started==1&&errors==2);
 assert(!updateTick()&&!closed);
 exited=1;code=2;assert(!updateTick()&&!updateProcess&&errors==2);
 checkUpdates();code=1;assert(!updateTick()&&errors==3&&!closed);
 checkUpdates();code=0;assert(!updateTick()&&errors==3&&!closed);
 exited=0;checkUpdates();signals=1;editing=1;assert(!updateTick());
 editing=0;busy=1;assert(!updateTick());busy=0;painting=1;assert(!updateTick());
 painting=0;assert(updateTick()&&closed==1);
}
