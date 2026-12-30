#pragma once
static Profile*editProfile(Str path){
 draft=options;
 Profile*p=profile(&draft,path);
 if(p)return p;
 if(draft.count==COUNT(draft.entries)){warn(window,L"Profile limit reached (256).");return 0;}
 p=&draft.entries[draft.count++];zero(*p);copy(p->custom.path,path);return p;
}
static void saveAutomation(I reset){
 if(!saveOptions(reset))return;
 for(D i=0;i<nr;i++)rows[i].checks=0;
 automate(GetTickCount64(),0);repaint();
}
static void finishCustom(void){
 Profile*p=editProfile(work.path);if(!p)return;
 p->mode=CUSTOM_GAME;p->custom=work;saveAutomation(0);
}
static H gameItems(Str path){
 H m=menu();Profile*p=profile(&options,path);D mode=p?p->mode:0;
 I unsafe=excludedBinary(path)||hasText(path,L"\\Windows\\");
 item(m,640,options.detect&SMART_DEFAULT?L"Automatic (Smart Game Boost)":L"Automatic (Performance Gaming)",mode==0,0);
 item(m,641,L"Balanced Gaming",mode==1,unsafe);
 item(m,642,L"Performance Gaming",mode==2,unsafe);
 for(I i=SMART_GAME;i<=LOW_GAME;i++)item(m,642+i,profileNames[i],mode==(D)i,unsafe);
 item(m,652,L"Smart CPU Affinity...",0,unsafe||!nsets);
 item(m,643,L"Custom Profile...",mode==3,unsafe);
 item(m,644,L"Disable for This Game",mode==4,0);
 divider(m);
 W prev[4096];I high=!gpuValue(path,prev,COUNT(prev))&&gpuChoice(prev)==3;
 item(m,645,L"Approve High Performance GPU...",high,unsafe);
 item(m,653,L"Export profile...",0,!p||!mode||mode==NO_GAME);
 item(m,654,L"Import profile...",0,unsafe);
 item(m,646,L"Delete game profile...",0,!p);
 if(!options.optimize)item(m,0,L"Enable in Options to apply profiles",0,1);
 return m;
}
static void customize(Str path){
 Profile*p=editProfile(path);if(!p)return;
 H root=menu();item(root,0,leaf(path),0,1);
 for(I k=0;k<NK;k++){
  H m=menu();D val=p->custom.value[k];I b=100+10*k;
  item(m,b,L"Unchanged",!val,0);divider(m);
  if(k==AFF||k==SETS)item(m,b+1,L"Select CPUs...",!!val,0);
  else for(D n=k==CPU?2:1;n<=levels[k];n++)item(m,b+n,labels[k][n-1],val==n,0);
  sub(root,m,kinds[k]);
 }
 item(root,301,L"Use High Performance power plan",p->power,0);
 item(root,302,L"Activate saved custom profile",p->mode==CUSTOM_GAME,0);
 I cmd=popup(root);if(!cmd)return;
 if(cmd==301){
  if(!p->power&&!ask(window,L"Switch the entire PC to High Performance when this game is running?"))return;
  p->power=!p->power;
 }else if(cmd>=100&&cmd<180){
  I k=(cmd-100)/10,n=cmd%10;
  if((k==AFF||k==SETS)&&n){
   work=p->custom;zero(picked);openGrid(k,1);customGrid=editing;return;
  }
  p->custom.value[k]=n;
 }
 p->mode=CUSTOM_GAME;saveAutomation(0);
}
#include "sharing.h"
static void gameAction(Str path,I cmd){
 if(cmd==652){smartAffinity(path);return;}
 if(cmd==653||cmd==654){shareProfile(path,cmd==654);return;}
 if(cmd==643){customize(path);return;}
 if(cmd==645){preference(path,3);return;}
 Profile*p=editProfile(path);if(!p)return;
 if(cmd>=647&&cmd<=651){
  if(!ask(window,L"Activate this preset when game optimization is enabled? Competitive uses High CPU and GPU. AAA uses Above Normal. Streaming keeps Normal CPU. Low-End uses Above Normal CPU and boost. Smart chooses by game name, logical CPUs and OBS. Incomplete presets are rolled back."))return;
  p->mode=cmd-642;
 }else if(cmd==639)p->excluded=!p->excluded;
 else if(cmd==646){
  if(!ask(window,L"Remove this game's profile? Automatic detection may still recognize it."))return;
  D was=p->excluded;zero(*p);p->excluded=was;copy(p->custom.path,path);
 }else if(cmd>=640&&cmd<=644){
  if(cmd==642&&!ask(window,L"Use High CPU and GPU priority, normal memory priority, Efficiency Mode off and Thread Boost on? High priority can affect other apps. Persistent GPU preference requires separate approval."))return;
  p->mode=cmd-640;
 }else return;
 saveAutomation(0);
}
static void browseProfiles(I exclusions){
 H root=menu();I countItems=0;
 for(D i=0;i<options.count;i++){
  Profile*p=options.entries+i;
  if(exclusions?!p->excluded:(!p->mode&&!fields(&p->custom)&&!p->power))continue;
  W row[320];fmt(row,L"%u. %.38ls",i+1,leaf(p->custom.path));
  item(root,i+1,row,0,0);countItems++;
 }
 if(!countItems)item(root,0,exclusions?L"No explicit exclusions":L"No saved game profiles",0,1);
 I n=popup(root);if(n<1||n>(I)options.count)return;
 W path[PATHLEN],msg[1500];copy(path,options.entries[n-1].custom.path);
 fmt(msg,L"%ls\n\n%ls",path,exclusions?L"Remove this explicit exclusion? Automatic game protection may still apply.":L"Manage the profile for this exact path?");
 if(ask(window,msg))gameAction(path,exclusions?639:popup(gameItems(path)));
}
#include "game_picker.h"
static const D settings[][4]={{65,75,85,95},{5,10,15,25},{3,5,10,20},{15,30,60,120}};
static void addOptions(H root,Target*game){
 item(root,501,L"Enable Pulse Balance",options.balance,0);
 H setup=menu();static const Str names[]={L"System CPU threshold",L"Process CPU threshold",L"Sustained load",L"Cooldown"};
 D current[]={options.pressure,options.share,options.delay,options.cooldown};
 for(I j=0;j<4;j++){
  H group=menu();
  for(I i=0;i<4;i++){W line[32];fmt(line,L"%u%ls",settings[j][i],j<2?L"%":L" seconds");item(group,520+4*j+i,line,current[j]==settings[j][i],0);}
  sub(setup,group,names[j]);
 }
 sub(root,setup,L"Configure Pulse Balance");item(root,502,L"Manage Exclusions...",0,0);
 item(root,503,L"Restore Default Settings...",0,0);
 H g=menu();
 item(g,504,L"Enable Automatic Game Optimization",options.optimize,0);
 item(g,516,L"Use Smart Game Boost by default",options.detect&SMART_DEFAULT,0);
 item(g,517,L"Background Optimizer during games",options.detect&QUIET_BACKGROUND,0);
 item(g,519,L"Stop automation and restore...",0,0);
 item(g,505,L"Automatically Detect Games",options.detect&1,0);
 item(g,515,L"Include Steam and Epic Games libraries",options.detect&2,!(options.detect&1));
 item(g,536,L"Include Xbox, EA and Ubisoft folders",options.detect&OTHER_STORES,!(options.detect&1));
 item(g,506,L"Exclude Games from Pulse Balance",options.protect,0);
 item(g,507,L"Restore Settings When Game Exits",options.restore,0);
 item(g,508,L"Show Optimization Notifications",options.notify,0);
 item(g,509,L"Allow Performance Gaming power plan",options.performancePower,0);
 divider(g);
 item(g,510,L"Manage Game Profiles...",0,0);
 item(g,513,L"Add Custom Game from File...",0,0);
 D error;I statusCode=verifyGame(game,view,count,&error);
 item(g,511,selectionLabel(statusCode),0,statusCode!=GAME_READY);
 if(upgradeBalanced(&options,0))item(g,514,L"Switch all Balanced profiles to Performance...",0,0);
 item(g,512,L"Reset Game Profiles...",0,0);
 sub(root,g,L"Game Optimization");divider(root);
}
static void optionCommand(I cmd,Target*game){
 draft=options;
 if(cmd>=520&&cmd<536){
  D*list[]={&draft.pressure,&draft.share,&draft.delay,&draft.cooldown};
  *list[(cmd-520)/4]=settings[(cmd-520)/4][cmd%4];
 }else switch(cmd){
 case 501:
  if(!draft.balance&&!ask(window,L"Temporarily lower CPU priority for sustained background load? Foreground apps, critical processes and explicit CPU rules are protected."))return;
  draft.balance=!draft.balance;break;
 case 502:browseProfiles(1);return;
 case 503:
  if(ask(window,L"Reset Balance thresholds and disable both engines? Saved game profiles, exclusions and Always rules are kept unless automation storage is damaged.")){
   Options*tmp=&draft;D n=configLocked?0:tmp->count;
   memset(tmp,0,offsetof(Options,entries));tmp->magic=0x104c5350;tmp->count=n;
   tmp->pressure=85;tmp->share=15;tmp->delay=5;tmp->cooldown=30;tmp->detect=3;tmp->protect=tmp->restore=tmp->notify=1;saveAutomation(1);
  }return;
 case 504:
  if(!draft.optimize&&!ask(window,L"Apply approved profiles automatically, including to running games? Unless Smart is selected, detected games use Performance Gaming (High CPU and GPU, Normal memory, Efficiency Mode off, Thread Boost on). Library detection can include non-game apps in game folders. Saved profiles and manual rules take precedence."))return;
  draft.optimize=!draft.optimize;break;
 case 516:
  if(!(draft.detect&SMART_DEFAULT)&&!ask(window,L"Choose Streaming for OBS, Low-End on up to four logical CPUs, Competitive for known e-sports games, AAA otherwise? This can raise CPU and GPU priority."))return;
  draft.detect^=SMART_DEFAULT;break;
 case 517:
  if(!(draft.detect&QUIET_BACKGROUND)&&!ask(window,L"While a game profile is active, temporarily lower eligible background browsers and chat apps using 2% CPU or more for the configured delay?"))return;
  draft.detect^=QUIET_BACKGROUND;break;
 case 518:
  if(!(draft.detect&AUTO_UPDATE)&&!ask(window,L"Check GitHub at startup and every 24 hours? Installation always needs confirmation."))return;
  draft.detect^=AUTO_UPDATE;break;
 case 519:
  if(!ask(window,L"Disable automatic optimization and Pulse Balance and restore temporary settings? Saved profiles and Always rules are kept."))return;
  draft.optimize=draft.balance=0;draft.restore=1;draft.detect&=~QUIET_BACKGROUND;break;
 case 505:draft.detect^=1;break;
 case 515:
  if(!(draft.detect&2)&&!ask(window,L"Recognize visible apps in Steam and Epic game folders? Non-game apps in these folders may also match. Use Disable for This Game to exclude individual programs."))return;
  draft.detect^=2;break;
 case 536:
  if(!(draft.detect&OTHER_STORES)&&!ask(window,L"Apply automatic detection to visible apps in XboxGames, EA Games, Origin Games and Ubisoft game folders? Tools in game folders may also match."))return;
  draft.detect^=OTHER_STORES;break;
 case 506:draft.protect=!draft.protect;break;
 case 507:
  if(draft.restore&&!ask(window,L"Keep an approved system-wide power plan active after the last game closes? Per-process changes expire automatically."))return;
  draft.restore=!draft.restore;break;
 case 508:draft.notify=!draft.notify;break;
 case 509:
  if(!draft.performancePower&&!ask(window,L"Allow Performance Gaming to activate High Performance for the entire computer? It may increase heat and battery use."))return;
  draft.performancePower=!draft.performancePower;break;
 case 510:browseProfiles(0);return;
 case 511:case 513:addGame(game,cmd==513);return;
 case 514:{
  W prompt[380];fmt(prompt,L"Switch %u saved Balanced Gaming profiles to Performance Gaming?\n\nHigh CPU and GPU priority can affect other apps. Custom profiles, disabled games and manual rules are kept.",upgradeBalanced(&draft,0));
  if(!ask(window,prompt))return;
  upgradeBalanced(&draft,1);break;
 }
 case 512:
  if(!ask(window,L"Delete all game profiles and disable automatic optimization? Always rules, explicit exclusions and Windows graphics preferences will be kept."))return;
  draft.optimize=draft.performancePower=0;
  for(D i=0;i<draft.count;i++){
   Profile*p=draft.entries+i;p->mode=p->power=0;zero(p->custom.value);
  }break;
 default:return;
 }
 saveAutomation(0);
}
