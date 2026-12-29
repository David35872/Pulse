#pragma once
static H window;
static W exe[PATHLEN],storage[512],backup[512],pending[512],folder[512];
static D myPid,mySession;
static I elevated,locked,needsBackup;
static Store db,stage;
static I diskPresent;
static const Str kinds[]={L"CPU Priority",L"CPU Affinity",L"I/O Priority",L"GPU Priority",L"Memory Priority",L"Efficiency Mode",L"CPU Sets",L"Thread Boost"};
static const Str labels[NK][6]={
 {L"Real Time",L"High",L"Above Normal",L"Normal",L"Below Normal",L"Idle"},
 {L"Custom mask"},{L"High",L"Normal",L"Low",L"Very Low"},
 {L"High",L"Above Normal",L"Normal",L"Below Normal",L"Idle"},
 {L"Normal",L"Below Normal",L"Medium",L"Low",L"Very Low"},
 {L"On",L"Off"},{L"Custom selection"},{L"On",L"Off"}
};
typedef struct {W text[512];I failed;D pid;U birth;} Event;
static Event history[200];
static D events;
static W status[512]=L"Right-click a process to change settings or save an Always rule.";
static I alarm;
static void eventFor(Str msg,I error,D pid,U birth){
 Time t;GetLocalTime(&t);Event*e=history+(events++%COUNT(history));
 fmt(e->text,L"%02u:%02u:%02u    %.460ls",t.hour,t.minute,t.second,msg);
 e->pid=pid;e->birth=birth;
 e->failed=alarm=error;copy(status,msg);
 if(window)InvalidateRect(window,0,0);
}
static void record(Str msg,I error){eventFor(msg,error,0,0);}
static I failed(Str what,D code){
 W msg[512],detail[256]={0};
 if(code<0x80000000u)FormatMessageW(0x1200,0,code,0,detail,COUNT(detail),0);
 if(wcschr(detail,L'\r'))*wcschr(detail,L'\r')=0;
 fmt(msg,L"%.170ls  [0x%08X]  %.230ls",what,code,detail);
 record(msg,1);warn(window,msg);return 0;
}
static I loadFile(Str file,Store*s){
 H f=CreateFileW(file,0x80000000,1,0,3,0x80,0);
 if(f==BAD)return GetLastError()==2?-1:0;
 D high=0,n=GetFileSize(f,&high),got=0;
 I ok=!high&&n<=sizeof(*s)&&ReadFile(f,s,n,&got,0)&&got==n&&validStore(s,n);
 CloseHandle(f);return ok;
}
static I atomicBackup(Str source,Str dest){
 W tmp[620];fmt(tmp,L"%ls-%u-%llu.tmp",dest,myPid,GetTickCount64());
 if(!CopyFileW(source,tmp,1))return 0;
 if(MoveFileExW(tmp,dest,9))return 1;
 D err=GetLastError();DeleteFileW(tmp);SetLastError(err);return 0;
}
static I initStorage(void){
 W local[260];
 if(SHGetFolderPathW(0,28,0,0,local))return 0;
 fmt(folder,L"%ls\\Pulse",local);
 if(!CreateDirectoryW(folder,0)&&GetLastError()!=183)return 0;
 fmt(storage,L"%ls\\rules.dat",folder);fmt(backup,L"%ls\\rules.bak",folder);
 fmt(pending,L"%ls\\rules-%u-%u.new",folder,myPid,(D)GetTickCount64());
 I a=loadFile(storage,&db);
 if(a==1){diskPresent=1;return 1;}
 zero(db);seal(&db);
 I b=loadFile(backup,&stage);
 if(a<0&&b<0)return 1;
 if(b==1&&ask(window,L"The current rules file is missing or invalid. Restore and use the last valid backup?")){
  db=stage;needsBackup=1;
  if(writeBytes(pending,&db,used(&db))&&MoveFileExW(pending,storage,9)){needsBackup=0;diskPresent=1;}
  else warn(window,L"Using backup in memory. Repair on disk failed.");
  return 1;
 }
 locked=1;warn(window,L"Rule storage could not be verified. Automation and saving are disabled. Keep a copy of the files before using Reset all saved rules in Options.");
 return 1;
}
static I commit(I reset){
 if(locked&&!reset){warn(window,L"Rules are locked. See Options.");return 0;}
 if(!validStore(&stage,used(&stage)))return failed(L"Invalid rule data",13);
 if(!reset&&!needsBackup){
  Store*disk=calloc(1,sizeof *disk);
  if(!disk)return failed(L"Cannot compare rules on disk",8);
  I statusOnDisk=loadFile(storage,disk);
  I equal=diskPresent?(statusOnDisk==1&&used(disk)==used(&db)&&!memcmp(disk,&db,used(&db))):statusOnDisk<0;
  free(disk);
  if(!equal)return failed(L"Rules changed outside Pulse or are unreadable. Restart Pulse before editing",13);
 }
 if(!writeBytes(pending,&stage,used(&stage)))return failed(L"Cannot write rules",GetLastError());
 I first=!reset&&!needsBackup&&!db.count;
 if(!reset&&!needsBackup&&!first){
  W tmp[512];fmt(tmp,L"%ls\\backup-%u-%u.new",folder,myPid,(D)GetTickCount64());
  if(!CopyFileW(storage,tmp,1)||!MoveFileExW(tmp,backup,9)){
   D err=GetLastError();DeleteFileW(pending);return failed(L"Cannot refresh backup",err);
  }
 }
 if(!MoveFileExW(pending,storage,9)){D code=GetLastError();DeleteFileW(pending);return failed(L"Cannot replace rules",code);}
 db=stage;diskPresent=1;locked=needsBackup=0;
 if(first){
  W tmp[512];fmt(tmp,L"%ls\\backup-%u-%u.new",folder,myPid,(D)GetTickCount64());
  if(!CopyFileW(storage,tmp,1)||!MoveFileExW(tmp,backup,9))
   failed(L"Rules saved, but first backup failed",GetLastError());
 }
 if(reset&&!DeleteFileW(backup)&&GetLastError()!=2)failed(L"Rules reset, but old backup remains",GetLastError());
 return 1;
}
static I saveRule(const Rule*r){
 stage=db;
 if(!update(&stage,r))return failed(L"Rule rejected or 512-rule limit reached",13);
 if(!commit(0))return 0;
 record(fields(r)?L"Always rule saved for future launches.":L"Always rule removed. Running processes are unchanged.",0);return 1;
}
#include "startup.h"
