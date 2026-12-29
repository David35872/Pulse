#pragma once
static I gamePathAllowed(Str path){
 if(!executablePath(path)||path[0]==L'\\'||hasText(path,L"\\Windows\\")||
    excludedBinary(path)||blockedName(leaf(path))||!lstrcmpiW(path,exe))return 0;
 Str name=leaf(path),dot=wcsrchr(name,L'.');
 return dot&&dot>name&&!lstrcmpiW(dot,L".exe");
}
static I selectionListed(const Target*t,Row*const*list,D length){
 if(t->pid<=4||t->pid==myPid||!t->birth)return 0;
 for(D i=0;i<length;i++)
  if(sameInstance(t->pid,t->birth,list[i]->pid,list[i]->birth))return 1;
 return 0;
}
enum {GAME_READY,GAME_GONE,GAME_RESTRICTED,GAME_UNSAFE,GAME_UNKNOWN};
static I verifyGame(Target*t,Row*const*list,D length,D*error){
 *error=0;
 if(!selectionListed(t,list,length))return GAME_GONE;
 H h=0;
 *error=acquire(t,0,&h);
 if(*error==1168||*error==87)return GAME_GONE;
 if(*error==5)return GAME_RESTRICTED;
 if(*error)return GAME_UNKNOWN;
 CloseHandle(h);
 return gamePathAllowed(t->path)?GAME_READY:GAME_UNSAFE;
}
