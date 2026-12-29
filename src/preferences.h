#pragma once
static W optionsPath[600],optionsBak[600];
static I configLocked,hasOptions;
static I readOptions(Str name,Options*o){
 H f=CreateFileW(name,0x80000000,1,0,3,0x80,0);
 if(f==BAD)return GetLastError()==2?-1:0;
 D high=0,n=GetFileSize(f,&high),got=0;
 I ok=!high&&n<=sizeof(*o)&&ReadFile(f,o,n,&got,0)&&got==n&&validOptions(o,n);
 CloseHandle(f);return ok;
}
static void loadOptions(void){
 fmt(optionsPath,L"%ls\\automation.dat",folder);fmt(optionsBak,L"%ls\\automation.bak",folder);
 defaults(&options);
 I a=readOptions(optionsPath,&draft);
 if(a==1){options=draft;hasOptions=1;return;}
 I b=readOptions(optionsBak,&draft);
 if(a<0&&b<0)return;
 if(b==1&&ask(window,L"Automation settings damaged or missing. Restore the last valid backup?")&&
   writeBytes(pending,&draft,optionSize(&draft))&&MoveFileExW(pending,optionsPath,9)){
  options=draft;hasOptions=1;return;
 }
 configLocked=1;record(L"Automation disabled. Restore defaults in Options or recover automation.dat.",1);
}
static I saveOptions(I reset){
 if(configLocked&&!reset)return failed(L"Automation settings locked. Restore defaults first",13);
 for(D i=draft.count;i>0;i--){
  Profile*p=&draft.entries[i-1];
  if(!p->mode&&!p->excluded&&!fields(&p->custom)&&!p->power){draft.count--;*p=draft.entries[draft.count];}
 }
 draft.checksum=optionHash(&draft);
 if(!validOptions(&draft,optionSize(&draft)))return failed(L"Invalid automation settings",13);
 if(!reset){
  Options*disk=calloc(1,sizeof *disk);if(!disk)return failed(L"Memory allocation",8);
  I statusFile=readOptions(optionsPath,disk);
  I unchanged=hasOptions?(statusFile==1&&disk->checksum==options.checksum):statusFile<0;
  free(disk);
  if(!unchanged)return failed(L"Automation file changed. Restart Pulse before editing",13);
 }
 if(!writeBytes(pending,&draft,optionSize(&draft)))return failed(L"Cannot save automation",last());
 if(hasOptions&&!reset){
  W tmp[620];fmt(tmp,L"%ls-%u.tmp",optionsBak,myPid);
  if(!CopyFileW(optionsPath,tmp,1)||!MoveFileExW(tmp,optionsBak,9)){
   D rc=last();DeleteFileW(pending);return failed(L"Cannot save backup",rc);
  }
 }
 if(!MoveFileExW(pending,optionsPath,9)){D rc=last();DeleteFileW(pending);return failed(L"Cannot replace automation",rc);}
 if((!hasOptions||reset)&&!CopyFileW(optionsPath,optionsBak,0))record(L"Could not initialize automation backup",1);
 options=draft;hasOptions=1;configLocked=0;
 record(L"Automation settings saved.",0);return 1;
}
