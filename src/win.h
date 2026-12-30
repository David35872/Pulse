#pragma once
#include <stddef.h>
typedef unsigned int D;
typedef int I;
typedef unsigned char B;
typedef unsigned short S;
typedef unsigned long long U;
typedef long long L;
typedef wchar_t W;
typedef const W *Str;
typedef void *H;
typedef struct {I x,y;} Point;
typedef struct {I l,t,r,b;} Rect;
typedef struct {D a;S b,c;B d[8];} Guid;
typedef struct {H window;D msg;U w;L l;D time;Point p;D priv;} Msg;
typedef struct {D size,style; L (*proc)(H,D,U,L);I cls,win;H instance,icon,cursor,background;Str menu,name;H small;} Class;
typedef struct {H dc;I erase;Rect area;I restore,inc;B reserved[32];} Paint;
typedef struct {D size;H window;D id,flags,message;H icon;W tip[128];D state,mask;W info[256];D version;W title[64];D infoflags;Guid guid;H balloon;} Tray;
typedef struct {W name[32],label[128];D flags;W id[128],key[128];} DisplayBody;
typedef struct {D size;DisplayBody d;} Display;
typedef struct {D size,usage,pid;U heap;D mod,threads,parent;I base;D flags;W name[260];} Entry;
typedef struct {S year,month,dayOfWeek,day,hour,minute,second,ms;} Time;
typedef struct {D size;I width,height;S planes,bpp;D compression,image;I xp,yp;D used,important;} Bitmap;
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define HKCU ((H)(L)-2147483647)
#define HKLM ((H)(L)-2147483646)
#define BAD ((H)(L)-1)
#define RES(n) ((Str)(U)(n))
#define STR2(x) L##x
#define STR(x) STR2(x)
#define NAME L"Pulse"
#define WMTRAY 0x8051
#define IDTRAY 101
#define fmt(buf,...) do{_snwprintf((buf),COUNT(buf)-1,__VA_ARGS__); (buf)[COUNT(buf)-1]=0;}while(0)
#define copy(buf,s) lstrcpynW((buf),(s),(I)COUNT(buf))
#define zero(obj) memset(&(obj),0,sizeof(obj))
#define API extern
API I CreatePipe(H*,H*,H,D);
API I SetHandleInformation(H,D,D);
API I PeekNamedPipe(H,H,D,D*,D*,D*);
API H FindFirstFileW(Str,H);
API I FindNextFileW(H,H);
API I FindClose(H);
API I MultiByteToWideChar(D,D,const char*,I,W*,I);
API H CreateEventW(H,I,I,Str);
API I CreateProcessW(Str,W*,H,H,I,D,H,Str,H,H);
API I GetExitCodeProcess(H,D*);
API D WaitForSingleObject(H,D);
API void Sleep(D);
API H GetModuleHandleW(Str);
API H LoadLibraryExW(Str,H,D);
API void *GetProcAddress(H,const char*);
API D GetSystemDirectoryW(W*,D);
API D GetLastError(void);
API void SetLastError(D);
API void ExitProcess(D);
API I CloseHandle(H);
API H LocalFree(H);
API D GetModuleFileNameW(H,W*,D);
API I CreateDirectoryW(Str,H);
API H CreateFileW(Str,D,D,H,D,D,H);
API I ReadFile(H,H,D,D*,H);
API I WriteFile(H,const void*,D,D*,H);
API D GetFileSize(H,D*);
API I FlushFileBuffers(H);
API I DeleteFileW(Str);
API I MoveFileExW(Str,Str,D);
API I CopyFileW(Str,Str,I);
API I RemoveDirectoryW(Str);
API D GetFileAttributesW(Str);
API D GetDriveTypeW(Str);
API H CreateMutexW(H,I,Str);
API D GetCurrentProcessId(void);
API H GetCurrentProcess(void);
API I ProcessIdToSessionId(D,D*);
API H OpenProcess(D,I,D);
API I GetProcessTimes(H,U*,U*,U*,U*);
API I QueryFullProcessImageNameW(H,D,W*,D*);
API I IsProcessCritical(H,I*);
API I GetProcessAffinityMask(H,U*,U*);
API I SetProcessAffinityMask(H,U);
API D GetPriorityClass(H);
API I SetPriorityClass(H,D);
API I GetProcessPriorityBoost(H,I*);
API I SetProcessPriorityBoost(H,I);
API D GetActiveProcessorCount(S);
API S GetActiveProcessorGroupCount(void);
API H CreateToolhelp32Snapshot(D,D);
API I Process32FirstW(H,Entry*);
API I Process32NextW(H,Entry*);
API U GetTickCount64(void);
API void GetLocalTime(Time*);
API I lstrcmpW(Str,Str);
API I lstrcmpiW(Str,Str);
API W *lstrcpynW(W*,Str,I);
API I lstrlenW(Str);
API D FormatMessageW(D,H,D,D,W*,D,H);
API Str GetCommandLineW(void);
API H FindResourceW(H,Str,Str);
API H LoadResource(H,H);
API H LockResource(H);
API D SizeofResource(H,H);
API I GetSystemPowerStatus(B*);
API I GetSystemTimes(U*,U*,U*);
API I GlobalMemoryStatusEx(H);
API I IsProcessInJob(H,H,I*);
API I GetLocaleInfoW(D,D,W*,I);
API I SetDefaultDllDirectories(D);
API I LookupAccountSidW(Str,H,W*,D*,W*,D*,D*);
API I LookupPrivilegeValueW(Str,Str,H);
API I AdjustTokenPrivileges(H,I,H,D,H,D*);
API I OpenProcessToken(H,D,H*);
API I GetTokenInformation(H,D,H,D,D*);
API I EqualSid(H,H);
API I RegGetValueW(H,Str,Str,D,D*,H,D*);
API I RegCreateKeyExW(H,Str,D,W*,D,D,H,H*,D*);
API I RegSetValueExW(H,Str,D,D,const void*,D);
API I RegDeleteValueW(H,Str);
API I RegCloseKey(H);
API I DrawIconEx(H,I,I,H,I,I,D,H,D);
API I DestroyIcon(H);
API I MessageBoxW(H,Str,Str,D);
API S RegisterClassExW(Class*);
API H CreateWindowExW(D,Str,Str,D,I,I,I,I,H,H,H,H);
API I DestroyWindow(H);
API I ShowWindow(H,I);
API I IsWindowVisible(H);
API I IsIconic(H);
API I AllowSetForegroundWindow(D);
API I SystemParametersInfoW(D,D,H,D);
API I GetWindowPlacement(H,H);
API H GetForegroundWindow(void);
API I SetForegroundWindow(H);
API H FindWindowW(Str,Str);
API H SetFocus(H);
API H GetFocus(void);
API I SetWindowPos(H,H,I,I,I,I,D);
API I GetWindowTextW(H,W*,I);
API I SetWindowTextW(H,Str);
API I GetWindowTextLengthW(H);
API H LoadImageW(H,Str,D,I,I,D);
API H LoadIconW(H,Str);
API H SetCursor(H);
API H LoadCursorW(H,Str);
API I EnumWindows(I(*)(H,L),L);
API D GetWindowThreadProcessId(H,D*);
API L GetWindowLongPtrW(H,I);
API H GetWindow(H,D);
API D RegisterWindowMessageW(Str);
API I GetMessageW(Msg*,H,D,D);
API I TranslateMessage(Msg*);
API L DispatchMessageW(Msg*);
API L DefWindowProcW(H,D,U,L);
API L SendMessageW(H,D,U,L);
API I PostMessageW(H,D,U,L);
API void PostQuitMessage(I);
API U SetTimer(H,U,D,H);
API I KillTimer(H,U);
API I GetClientRect(H,Rect*);
API I GetCursorPos(Point*);
API I ClientToScreen(H,Point*);
API I ScreenToClient(H,Point*);
API I TrackMouseEvent(H);
API I UpdateWindow(H);
API I InvalidateRect(H,const Rect*,I);
API H BeginPaint(H,Paint*);
API I EndPaint(H,Paint*);
API I FillRect(H,const Rect*,H);
API I DrawTextW(H,Str,I,Rect*,D);
API H CreatePopupMenu(void);
API I AppendMenuW(H,D,U,Str);
API I DestroyMenu(H);
API I TrackPopupMenu(H,D,I,I,I,H,Rect*);
API I EnumDisplayDevicesW(Str,D,Display*,D);
API short GetKeyState(I);
API H SetCapture(H);
API I ReleaseCapture(void);
API I SetProcessDPIAware(void);
API H GetDC(H);
API I ReleaseDC(H,H);
API I SetMenuInfo(H,H);
API I SetViewportOrgEx(H,I,I,Point*);
API I Polyline(H,const Point*,I);
API H CreatePen(I,I,D);
API H CreateCompatibleDC(H);
API H CreateCompatibleBitmap(H,I,I);
API I DeleteDC(H);
API H SelectObject(H,H);
API I DeleteObject(H);
API H CreateSolidBrush(D);
API H GetStockObject(I);
API D SetDCBrushColor(H,D);
API D SetTextColor(H,D);
API D SetBkColor(H,D);
API I SetBkMode(H,I);
API I Polygon(H,const Point*,I);
API I RoundRect(H,I,I,I,I,I,I);
API I BitBlt(H,I,I,I,I,H,I,I,D);
API H CreateFontW(I,I,I,I,I,D,D,D,D,D,D,D,D,Str);
API I GetDeviceCaps(H,I);
API I DwmGetWindowAttribute(H,D,H,D);
API I DwmSetWindowAttribute(H,D,H,D);
API U SHGetFileInfoW(Str,D,H,D,D);
API I Shell_NotifyIconW(D,Tray*);
API I ShellExecuteExW(H);
API H ShellExecuteW(H,Str,Str,Str,Str,I);
API I SHGetFolderPathW(H,I,H,D,W*);
API W **CommandLineToArgvW(Str,I*);
API I CoInitializeEx(H,D);
API void CoUninitialize(void);
API I CoCreateInstance(const Guid*,H,D,const Guid*,H*);
API D PowerEnumerate(H,const Guid*,const Guid*,D,D,H,D*);
API D PowerReadFriendlyName(H,const Guid*,const Guid*,const Guid*,H,D*);
API D PowerGetActiveScheme(H,Guid**);
API D PowerSetActiveScheme(H,const Guid*);
#ifdef _MSC_VER
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <string.h>
#else
API I _snwprintf(W*,U,Str,...);
API H memset(H,I,U);
API H memcpy(H,const void*,U);
API I memcmp(const void*,const void*,U);
API H memmove(H,const void*,U);
API W *wcsrchr(Str,W);
API W *wcschr(Str,W);
API W *wcsstr(Str,Str);
API H calloc(U,U);
API void free(H);
API void qsort(H,U,U,I(*)(const void*,const void*));
#endif
API I BCryptGenRandom(H,B*,D,D);
API I BCryptOpenAlgorithmProvider(H*,Str,Str,D);
API I BCryptHash(H,B*,D,B*,D,B*,D);
API I BCryptCloseAlgorithmProvider(H,D);
API I ConvertStringSecurityDescriptorToSecurityDescriptorW(Str,D,H*,D*);
#ifdef PULSE_GNU
U __stack_chk_guard;
__attribute__((noreturn,no_stack_protector)) void __stack_chk_fail(void){ExitProcess(0xc0000409u);__builtin_trap();}
#define ENTRY(fn) __attribute__((no_stack_protector)) void start(void){if(BCryptGenRandom(0,(B*)&__stack_chk_guard,8,2)||!__stack_chk_guard)ExitProcess(1);else ExitProcess(fn());}
#endif
_Static_assert(sizeof(void*)==8 && sizeof(W)==2,"Win64 only");
_Static_assert(sizeof(Class)==80 && sizeof(Tray)==976 && sizeof(Entry)==568 && sizeof(Paint)==72 && sizeof(Msg)==48,"Win64 ABI mismatch");
static Str leaf(Str path){Str p=wcsrchr(path,L'\\');return p?p+1:path;}
static I ask(H owner,Str question){return MessageBoxW(owner,question,NAME,0x134)==6;}
static void warn(H owner,Str message){MessageBoxW(owner,message,NAME,0x30);}
static I writeBytes(Str path,const void*data,D size){
 H f=CreateFileW(path,0x40000000,0,0,1,0x80,0);
 if(f==BAD)return 0;
 D n=0;I ok=WriteFile(f,data,size,&n,0)&&n==size&&FlushFileBuffers(f);
 D error=GetLastError();CloseHandle(f);if(!ok){DeleteFileW(path);SetLastError(error?error:29);}return ok;
}
#define RUNNAME L"Pulse Process Manager"
#define RUNKEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
static I regWrite(Str key,Str label,Str value){
 H k;I rc=RegCreateKeyExW(HKCU,key,0,0,0,2,0,&k,0);
 if(rc)return rc;
 rc=value?RegSetValueExW(k,label,0,1,value,(lstrlenW(value)+1)*2):RegDeleteValueW(k,label);
 RegCloseKey(k);return rc==2&&!value?0:rc;
}
static void runCommand(W *buf,Str file){
 _snwprintf(buf,1023,L"\"%ls\" --tray",file);buf[1023]=0;
}
static I registered(Str path){
 W value[1024],cmd[1024];D len=sizeof value;runCommand(cmd,path);
 return !RegGetValueW(HKCU,RUNKEY,RUNNAME,2,0,value,&len)&&!lstrcmpiW(value,cmd);
}
