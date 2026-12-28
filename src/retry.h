#pragma once
typedef struct {
 D size,mask;H owner;Str verb,file,params,dir;I show;
 H instance,idList;Str className;H key;D hotkey;H icon,process;
} ShellRun;
_Static_assert(sizeof(ShellRun)==112,"Win64 SHELLEXECUTEINFOW");
static I decimal32(Str p,D*out){
 if(!p||!*p)return 0;
 U n=0;
 for(;*p;p++){
  if(*p<L'0'||*p>L'9')return 0;
  n=n*10+(*p-L'0');if(n>0xffffffffu)return 0;
 }
 *out=(D)n;return 1;
}
static D runIOOnce(I argc,W**argv){
 D hi,lo,v;Target target={0};
 if(argc!=7||!decimal32(argv[2],&target.pid)||!decimal32(argv[3],&hi)||
    !decimal32(argv[4],&lo)||!decimal32(argv[5],&v)||!v||v>4||
    lstrlenW(argv[6])>=PATHLEN||!executablePath(argv[6]))return 87;
 target.birth=((U)hi<<32)|lo;copy(target.path,argv[6]);
 hardware();if(!elevated)return NO_PRIV;
 H h=0;D code=acquire(&target,1,&h);
 if(code)return code;
 W prompt[1400];fmt(prompt,L"Confirm this single administrator action.\n\n%ls (PID %u)\nI/O Priority   %ls",target.path,target.pid,labels[IO][v-1]);
 if(!ask(0,prompt)){CloseHandle(h);return 1223;}
 Rule r={0};r.value[IO]=v;code=applySetting(h,IO,&r);
 CloseHandle(h);return code;
}
static D retryIO(const Target*t,H original,D value){
 W msg[1400],params[1400];
 fmt(msg,L"Windows requires extra permission for I/O Priority - %ls.\n\n%ls (PID %u)\n\nRetry once through Windows administrator approval? This does not elevate Pulse permanently or change the saved rule.",labels[IO][value-1],t->path,t->pid);
 if(!ask(window,msg))return 1223;
 if(wcschr(t->path,L'"'))return 87;
 fmt(params,L"--io-once %u %u %u %u \"%ls\"",t->pid,(D)(t->birth>>32),(D)t->birth,value,t->path);
 ShellRun run={0};run.size=sizeof run;run.mask=0x40|0x100|0x400;
 run.owner=window;run.verb=L"runas";run.file=exe;run.params=params;run.show=1;
 I com=CoInitializeEx(0,6);D code=0;
 if(!ShellExecuteExW(&run))code=last();
 else if(!run.process)code=6;
 else{
  D wait=WaitForSingleObject(run.process,10000);
  if(wait)code=wait==258?1460:last();
  else if(!GetExitCodeProcess(run.process,&code))code=last();
  CloseHandle(run.process);
 }
 if(com>=0)CoUninitialize();
 if(code)return code;
 D actual=0;Mask unused;
 code=readSetting(original,IO,&actual,&unused);
 return code?code:(actual==value?0:13);
}
