#pragma once
static I backgroundSession;
static I broadcast(Str name){
 return !lstrcmpiW(name,L"obs64.exe")||!lstrcmpiW(name,L"obs32.exe")||!lstrcmpiW(name,L"Streamlabs OBS.exe");
}
static I backgroundApp(Str name){
 if(!backgroundSession)return 0;
 static const Str allowed[]={L"chrome.exe",L"brave.exe",L"firefox.exe",L"msedge.exe",L"Discord.exe",L"slack.exe"};
 for(D i=0;i<COUNT(allowed);i++)if(!lstrcmpiW(allowed[i],name))return 1;
 return 0;
}
static D chooseSmart(Str name,D logical,I obs){
 static const Str competitive[]={L"cs2.exe",L"VALORANT-Win64-Shipping.exe",L"FortniteClient-Win64-Shipping.exe",L"RocketLeague.exe",L"dota2.exe",L"Overwatch.exe",L"League of Legends.exe"};
 if(obs)return STREAM_GAME;
 if(logical<=4)return LOW_GAME;
 for(D i=0;i<COUNT(competitive);i++)if(!lstrcmpiW(name,competitive[i]))return COMP_GAME;
 return AAA_GAME;
}
static D physicalSelection(Mask*mask,I fastest,D*classes){
 B highest=0,lowest=255;zero(*mask);
 for(D i=0;i<nsets;i++){if(cores[i].eff>highest)highest=cores[i].eff;if(cores[i].eff<lowest)lowest=cores[i].eff;}
 *classes=highest!=lowest;
 for(D i=0;i<nsets;i++){
  if(fastest&&cores[i].eff!=highest)continue;
  D j=0;
  while(j<i&&(!has(mask,j)||cores[j].group!=cores[i].group||physicalCore[j]!=physicalCore[i]))j++;
  if(j==i)flip(mask,i);
 }
 return total(mask);
}
