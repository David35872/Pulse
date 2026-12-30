#include <assert.h>
#include "../src/win.h"
#include "../src/core.h"
#include "../src/policy.h"
#ifndef _MSC_VER
W*wcsrchr(Str s,W c){W*p=0;while(*s){if(*s==c)p=(W*)s;s++;}return p;}
I lstrcmpiW(Str a,Str b){
 while(*a&&lowerAscii(*a)==lowerAscii(*b)){a++;b++;}
 return lowerAscii(*a)-lowerAscii(*b);
}
#endif
int main(void){
 assert(extraFolder(L"D:\\XboxGames\\Game\\Content\\game.exe"));
 assert(extraFolder(L"D:\\EA Games\\Game\\game.exe"));
 assert(extraFolder(L"D:\\Ubisoft Game Launcher\\games\\Game\\game.exe"));
 assert(!extraFolder(L"D:\\otherXboxGames\\Game\\game.exe"));
 assert(!extraFolder(L"D:\\EA Games\\helper.exe"));
 assert(storeFolder(L"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Odd Game\\Run.exe"));
 assert(storeFolder(L"D:\\SteamLibrary\\SteamApps\\Common\\Future\\Bin\\Game.exe"));
 assert(storeFolder(L"C:\\Users\\Me\\Epic Games\\One\\X.exe"));
 assert(storeFolder(L"F:\\EpicGames\\Alien\\bin\\Alien.exe"));
 assert(!storeFolder(L"C:\\Games\\NotEpic Games\\One\\X.exe"));
 assert(!storeFolder(L"C:\\Epic Games\\Setup.exe"));
 assert(!storeFolder(L"D:\\steamapps\\common2\\One\\Game.exe"));
 assert(!storeCandidate(L"D:\\steamapps\\common\\One\\Helper.exe"));
 assert(!storeCandidate(L"D:\\Epic Games\\One\\CrashReporter.exe"));
 assert(!storeCandidate(L"D:\\Epic Games\\One\\EasyAntiCheat.exe"));
 assert(!storeCandidate(L"D:\\Epic Games\\One\\..\\x.exe"));
 assert(storeCandidate(L"D:\\Epic Games\\One\\Game-Win64-Shipping.exe"));
 defaults(&draft);options=draft;
 assert(!options.balance&&!options.optimize&&options.detect&&options.protect);
 assert(pressureState(&options,85,1500,0)==1);
 assert(pressureState(&options,84,1500,0)<0);
 assert(pressureState(&options,80,1300,1)==0);
 assert(pressureState(&options,60,1300,1)<0);
 assert(!detectTitle(L"C:\\Tools\\javaw.exe"));
 assert(!detectTitle(L"C:\\Games\\cs2.exe"));
 assert(detectTitle(L"D:\\Steam\\CS\\game\\bin\\win64\\CS2.exe"));
 assert(detectTitle(L"C:\\Users\\Me\\.minecraft\\runtime\\java\\bin\\javaw.exe"));
 assert(detectTitle(L"C:\\Games\\FiveM.app\\data\\FiveM_b3095_GTAProcess.exe"));
 assert(excludedBinary(L"C:\\Games\\EpicGamesLauncher.exe"));
 assert(excludedBinary(L"D:\\Game\\EasyAntiCheat_EOS.exe"));
 for(D i=0;i<COUNT(catalog);i++){
  W s[512]={L'C',L':',0};D j=2;
  for(Str z=catalog[i].folder;*z;z++)s[j++]=*z;
  s[j++]=L'\\';
  for(Str z=catalog[i].image;*z;z++)s[j++]=*z;
  assert(knownImage(catalog[i].image)&&detectTitle(s)&&!excludedBinary(s));
 }
 Profile*p=options.entries;options.count=1;
 memcpy(p->custom.path,L"D:\\Apps\\abc.exe",sizeof(L"D:\\Apps\\abc.exe"));
 p->excluded=1;options.checksum=optionHash(&options);
 assert(profile(&options,L"D:\\Apps\\abc.exe")==p&&!profile(&options,L"E:\\Apps\\abc.exe"));
 assert(validOptions(&options,optionSize(&options)));
 assert(!validOptions(&options,optionSize(&options)-1));
 options.delay++;assert(!validOptions(&options,optionSize(&options)));
 assert(gameMode(&options,p,L"Game")==PERF_GAME);
 Str cs=detectTitle(L"D:\\CS\\game\\bin\\win64\\cs2.exe");
 assert(gameMode(&options,0,cs)==PERF_GAME&&!gameMode(&options,0,0));
 options.detect=0;assert(!gameMode(&options,0,cs));
 p->mode=BALANCED_GAME;assert(gameMode(&options,p,cs)==BALANCED_GAME);
 draft=options;draft.count=4;draft.entries[1].mode=CUSTOM_GAME;draft.entries[2].mode=NO_GAME;
 assert(upgradeBalanced(&draft,0)==1&&draft.entries[0].mode==BALANCED_GAME);
 assert(upgradeBalanced(&draft,1)==1&&upgradeBalanced(&draft,1)==0);
 assert(draft.entries[0].mode==PERF_GAME&&draft.entries[0].excluded);
 assert(draft.entries[1].mode==CUSTOM_GAME&&draft.entries[2].mode==NO_GAME&&!draft.entries[3].mode);
 assert(gameMode(&options,draft.entries,0)==PERF_GAME);
 options.detect=1;
 p->mode=NO_GAME;assert(!gameMode(&options,p,L"Game"));
 p->mode=CUSTOM_GAME;p->custom.value[CPU]=1;options.checksum=optionHash(&options);
 assert(!validOptions(&options,optionSize(&options)));
 Rule r;preset(BALANCED_GAME,&r,0);assert(r.value[CPU]==3&&r.value[MEM]==1&&fields(&r)==2);
 preset(PERF_GAME,&r,0);assert(r.value[CPU]==2&&r.value[GPU]==1&&r.value[BOOST]&&r.value[ECO]==2&&!r.value[AFF]&&!r.value[SETS]);
 return 0;
}
