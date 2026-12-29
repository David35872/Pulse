#pragma once
#include "game_target.h"
typedef struct {
 D size;H owner,instance;Str filter;W*custom;D customSize,index;
 W*file;D maxFile;W*fileTitle;D titleSize;Str directory,title;
 D flags;S offset,extension;Str defaultExt;L data;H hook;Str templateName;
 H reserved;D unused,extra;
} GameOpenFile;
_Static_assert(sizeof(GameOpenFile)==152&&offsetof(GameOpenFile,flags)==96,"OPENFILENAMEW x64");
static I chooseGame(W*path){
 static H dialog;
 if(!dialog)dialog=LoadLibraryExW(L"comdlg32.dll",0,0x800);
 if(!dialog)return failed(L"Cannot load the Windows file picker",last());
 I (*openFile)(GameOpenFile*);
 D (*dialogError)(void);
 PROC(openFile,dialog,GetOpenFileNameW);
 PROC(dialogError,dialog,CommDlgExtendedError);
 if(!openFile||!dialogError)return failed(L"Windows file picker unavailable",127);
 GameOpenFile f={0};
 f.size=sizeof f;f.owner=window;f.file=path;f.maxFile=PATHLEN;
 f.title=L"Choose the game's executable";
 f.filter=L"Game executables (*.exe)\0*.exe\0";f.index=1;
 f.flags=0x80000|0x1000|0x800|8|4;
 path[0]=0;
 I com=CoInitializeEx(0,6);
 I ok=openFile(&f);
 D code=ok?0:dialogError();
 if(com>=0)CoUninitialize();
 if(!ok){
  if(code){
   W msg[192];
   fmt(msg,L"Windows file picker failed (dialog code 0x%04X). Try a shorter path or select the running game.",code);
   record(msg,1);warn(window,msg);
  }
  return 0;
 }
 if(!gamePathAllowed(path)){
  warn(window,L"Choose a local game .exe. Windows components, launchers, anti-cheat tools and Pulse are excluded.");return 0;
 }
 D attributes=GetFileAttributesW(path);
 if(attributes==0xffffffffu)return failed(L"Cannot verify the selected game file",last());
 if(attributes&(0x10|0x400)){
  warn(window,L"Select the actual executable instead of a folder or file link.");return 0;
 }
 return 1;
}
static Str selectionLabel(I status){
 switch(status){
 case GAME_READY:return L"Add Selected Process...";
 case GAME_GONE:return L"Select a running game to add it";
 case GAME_UNSAFE:return L"Selected program is excluded";
 case GAME_RESTRICTED:return L"Read-only process - choose a file";
 default:return L"Unverified process - choose a file";
 }
}
static void addGame(Target*t,I fromDisk){
 if(!fromDisk){
  D err;I state=verifyGame(t,view,count,&err);
  if(state==GAME_UNKNOWN){failed(L"Could not verify the selected process. Use Add Custom Game from File",err);return;}
  if(state!=GAME_READY){
   Str reason=state==GAME_GONE?L"The selection changed or the game closed.":
    state==GAME_UNSAFE?L"This program is excluded from game optimization.":
    L"Pulse cannot verify this process under the current permissions.";
   W msg[384];fmt(msg,L"%ls\n\nChoose the game's .exe instead? Saving a profile does not grant process access.",reason);
   if(!ask(window,msg))return;
   fromDisk=1;
  }
 }
 if(fromDisk&&!chooseGame(t->path))return;
 W msg[1500];fmt(msg,L"Choose a profile for this exact executable?\n\n%ls\n\nChoose Performance Gaming for high CPU and GPU priority. Pulse only applies profiles when automatic optimization is enabled and process checks pass.",t->path);
 if(ask(window,msg))gameAction(t->path,popup(gameItems(t->path)));
}
