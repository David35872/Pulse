#include "shortcut.h"
static Str volatile setupTitle=L"Pulse Setup";
#ifdef PULSE_GNU
__attribute__((noinline))
#endif
static I run(void){
 SetDefaultDllDirectories(0x800);
 W base[260],programs[260],dir[512],target[512],link[512],temp[512],msg[1500];
 if(SHGetFolderPathW(0,28,0,0,base)||SHGetFolderPathW(0,2,0,0,programs)){
  warn(0,L"Windows profile folders unavailable.");return 1;
 }
 fmt(dir,L"%ls\\Programs",base);fmt(target,L"%ls\\Programs\\Pulse\\Pulse.exe",base);
 fmt(link,L"%ls\\Pulse.lnk",programs);fmt(temp,L"%ls\\Programs\\Pulse\\Pulse-%u-%u.new",base,GetCurrentProcessId(),(D)GetTickCount64());
 if(lstrlenW(temp)>=260||lstrlenW(target)>248||lstrlenW(link)>255){warn(0,L"Profile path too long for this installer. Use the portable version.");return 1;}
 if(FindWindowW(L"Pulse.ProcessManager.Main.1",0)){warn(0,L"Choose Exit in the Pulse tray menu before installing or removing Pulse.");return 1;}
 I exists=GetFileAttributesW(target)!=0xffffffffu;
 if(exists){
  fmt(msg,L"Pulse is installed at\n%ls\n\nYes  -  Reinstall from this package\nNo  -  Remove Pulse\nCancel  -  Leave unchanged",target);
  I answer=MessageBoxW(0,msg,setupTitle,0x223);
  if(answer==2)return 0;
  if(answer==7){
   if(!ask(0,L"Delete the installed Pulse.exe, its Start menu shortcut and its sign-in entry? Local rules are retained."))return 0;
   if(!DeleteFileW(target)){warn(0,L"Cannot remove Pulse.exe. Check permissions.");return 1;}
   I ok=DeleteFileW(link)||GetLastError()==2;
   if(registered(target)&&regWrite(RUNKEY,RUNNAME,0))ok=0;
   fmt(dir,L"%ls\\Programs\\Pulse",base);RemoveDirectoryW(dir);
   MessageBoxW(0,ok?L"Pulse removed. Remove any desktop shortcut manually. Saved rules remain in %LOCALAPPDATA%\\Pulse.":L"Program removed. Could not remove all shortcuts or sign-in settings.",NAME,ok?64:48);
   return !ok;
  }
 }
 fmt(msg,L"Install Pulse for this account?\n\n%ls\n\nSetup creates or replaces the Pulse Start menu shortcut and launches the app. Startup at sign-in defaults to ON. Change it in Main > Start at sign-in. Keep this installer to remove Pulse.",target);
 if(!ask(0,msg))return 0;
 H resource=FindResourceW(0,RES(101),RES(10));
 if(!resource){warn(0,L"Missing executable resource.");return 1;}
 D size=SizeofResource(0,resource);H data=LockResource(LoadResource(0,resource));
 if(!data||size<1024){warn(0,L"Invalid installation resource.");return 1;}
 CreateDirectoryW(dir,0);fmt(dir,L"%ls\\Programs\\Pulse",base);CreateDirectoryW(dir,0);
 if(!writeBytes(temp,data,size)){warn(0,L"Cannot create temporary application file.");return 1;}
 if(!MoveFileExW(temp,target,9)){
  DeleteFileW(temp);warn(0,L"Could not install Pulse. Check permissions and close any running copy.");return 1;
 }
 H installed=CreateFileW(target,0x80000000,1,0,3,0x80,0);
 D high=0;
 I valid=installed!=(H)-1&&GetFileSize(installed,&high)==size&&!high;
 B buffer[4096];
 for(D offset=0;valid&&offset<size;){
  D count=size-offset,n=0;
  if(count>sizeof buffer)count=sizeof buffer;
  valid=ReadFile(installed,buffer,count,&n,0)&&n==count&&!memcmp(buffer,(B*)data+offset,count);
  offset+=count;
 }
 if(!valid){
  if(installed!=(H)-1)CloseHandle(installed);
  warn(0,L"Installed file could not be verified. Pulse was not launched.");return 1;
 }
 if(!shortcut(target,link))warn(0,L"The program was installed, but Start menu shortcut creation failed.");
 W desktop[260],desktopLink[512];
 if(!SHGetFolderPathW(0,16,0,0,desktop)){
  fmt(desktopLink,L"%ls\\Pulse.lnk",desktop);
  if(GetFileAttributesW(desktopLink)==0xffffffffu&&ask(0,L"Create a Pulse shortcut on your desktop?")&&!shortcut(target,desktopLink))warn(0,L"Could not create the desktop shortcut.");
 }
 if((L)ShellExecuteW(0,L"open",target,0,dir,1)<=32){
  CloseHandle(installed);warn(0,L"Installation completed. Windows could not start Pulse.");return 1;
 }
 CloseHandle(installed);return 0;
}
#ifdef _MSC_VER
int WinMain(H a,H b,char*c,I d){(void)a;(void)b;(void)c;(void)d;return run();}
#else
ENTRY(run)
#endif
