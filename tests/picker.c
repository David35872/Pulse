#include "../src/main.c"
API I EnumChildWindows(H,I(*)(H,L),L);
API I GetClassNameW(H,W*,I);
API H GetParent(H);
static I acceptFile,sawDialog;
static W sample[PATHLEN];
static U deadline;
static I setName(H control,L unused){
 (void)unused;
 W cls[64],parent[64];
 if(!GetClassNameW(control,cls,COUNT(cls))||lstrcmpW(cls,L"Edit")||!IsWindowVisible(control))return 1;
 if(!GetClassNameW(GetParent(control),parent,COUNT(parent))||lstrcmpW(parent,L"ComboBox"))return 1;
 if(!SetWindowTextW(control,sample))return 1;
 puts("Filled the file name field");
 return 0;
}
static void driveDialog(H w,D message,U timer,D now){
 (void)w;(void)message;(void)timer;(void)now;
 if(GetTickCount64()>deadline){printf("Timed out. Open=%d, dialog seen=%d\n",acceptFile,sawDialog);fflush(stdout);ExitProcess(33);}
 H box=FindWindowW(L"#32770",L"Choose the game's executable");
 D owner=0;
 if(!box||!IsWindowVisible(box)||!GetWindowThreadProcessId(box,&owner)||owner!=GetCurrentProcessId())return;
 if(!sawDialog)puts(acceptFile?"Selecting the test file":"Closing via Cancel");
 sawDialog=1;
 if(acceptFile)EnumChildWindows(box,setName,0);
 PostMessageW(box,0x111,acceptFile?1:2,0);
}
int main(void){
 W path[PATHLEN];
 if(!GetModuleFileNameW(0,sample,COUNT(sample)))return 30;
 deadline=GetTickCount64()+15000;
 U timer=SetTimer(0,0,500,(H)driveDialog);
 if(!timer)return 31;
 if(chooseGame(path)||!sawDialog||events)return 32;
 acceptFile=1;sawDialog=0;
 if(!chooseGame(path)||!sawDialog||lstrcmpiW(path,sample)||events)return 34;
 KillTimer(0,timer);
 puts("PASS - native file picker cancellation and selection of the test executable");
 return 0;
}
