#include "../src/main.c"
static I acceptFile,sawDialog;
static W sample[PATHLEN];
static U deadline;
static void driveDialog(H w,D message,U timer,D now){
 (void)w;(void)message;(void)timer;(void)now;
 if(GetTickCount64()>deadline)ExitProcess(33);
 H box=FindWindowW(L"#32770",L"Choose the game's executable");
 D owner=0;
 if(!box||!IsWindowVisible(box)||!GetWindowThreadProcessId(box,&owner)||owner!=GetCurrentProcessId())return;
 sawDialog=1;
 if(acceptFile)SendMessageW(box,0x468,0x480,(L)sample);
 PostMessageW(box,0x111,acceptFile?1:2,0);
}
int main(void){
 W path[PATHLEN];
 if(!GetModuleFileNameW(0,sample,COUNT(sample)))return 30;
 deadline=GetTickCount64()+15000;
 U timer=SetTimer(0,0,350,(H)driveDialog);
 if(!timer)return 31;
 if(chooseGame(path)||!sawDialog||events)return 32;
 acceptFile=1;sawDialog=0;
 if(!chooseGame(path)||!sawDialog||lstrcmpiW(path,sample)||events)return 34;
 KillTimer(0,timer);
 puts("PASS - native file picker cancellation and selection of the test executable");
 return 0;
}
