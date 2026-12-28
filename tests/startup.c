#include <assert.h>
#include <stdio.h>
#include "../src/win.h"
static W exe[1024],current[1024],pref[1024];
static I writes,errors,deny;
I lstrlenW(Str s){I n=0;while(s[n])n++;return n;}
I lstrcmpW(Str a,Str b){while(*a&&*a==*b){a++;b++;}return *a-*b;}
I lstrcmpiW(Str a,Str b){return lstrcmpW(a,b);}
W*lstrcpynW(W*d,Str s,I cap){I i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;return d;}
W*wcschr(Str a,W c){while(*a&&*a!=c)a++;return *a==c?(W*)a:0;}
W*wcsrchr(Str a,W c){W*last=0;while(*a){if(*a==c)last=(W*)a;a++;}return last;}
I _snwprintf(W*b,U n,Str fmtstr,...){
 __builtin_va_list args;__builtin_va_start(args,fmtstr);
 Str path=__builtin_va_arg(args,Str);__builtin_va_end(args);
 *b=L'"';lstrcpynW(b+1,path,(I)n-1);I used=lstrlenW(b);
 lstrcpynW(b+used,L"\" --tray",(I)n-used);return lstrlenW(b);
}
I RegGetValueW(H root,Str key,Str name,D flags,D*type,H dst,D*len){
 Str value=lstrcmpW(key,RUNKEY)?pref:current;
 if(!*value)return 2;
 lstrcpynW(dst,value,*len/2);return 0;
}
I RegCreateKeyExW(H root,Str key,D a,W*b,D c,D d,H e,H*k,D*f){*k=(H)key;return deny?5:0;}
I RegSetValueExW(H k,Str name,D reserved,D type,const void*value,D size){
 if(!lstrcmpW(k,RUNKEY)){copy(current,value);writes++;}else copy(pref,value);return 0;
}
I RegCloseKey(H k){return 0;}
I RegDeleteValueW(H k,Str name){current[0]=0;return 0;}
static void record(Str msg,I error){errors+=error;}
static I failed(Str msg,D error){errors++;return 0;}
#include "../src/startup.h"
int main(void){
 copy(exe,L"C:\\My Apps\\Pulse.exe");onboarding();
 assert(!lstrcmpW(current,L"\"C:\\My Apps\\Pulse.exe\" --tray")&&writes==1);
 onboarding();assert(writes==1);
 copy(exe,L"D:\\Pulse.exe");onboarding();assert(writes==2&&registered(exe));
 assert(changeStartup(0));onboarding();assert(!*current&&writes==2);
 assert(changeStartup(1));current[0]=0;onboarding();assert(!*current);
 *pref=0;copy(current,L"Other");onboarding();assert(!lstrcmpW(current,L"Other")&&errors==1);
 *current=0;deny=1;onboarding();assert(!*current&&errors==2);
 deny=0;for(int i=0;i<280;i++)exe[i]=L'a';exe[280]=0;onboarding();assert(!*current&&errors==3);
 puts("PASS - first launch, quoted paths, migration, opt-out, external changes, access denied and length");
}
