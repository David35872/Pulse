#pragma once
typedef struct {Str title,image,folder;} GameSpec;
static const GameSpec catalog[]={
 {L"Counter-Strike 2",L"cs2.exe",L"\\game\\bin\\win64\\"},
 {L"Fortnite",L"FortniteClient-Win64-Shipping.exe",L"\\FortniteGame\\Binaries\\Win64\\"},
 {L"VALORANT",L"VALORANT-Win64-Shipping.exe",L"\\VALORANT\\live\\ShooterGame\\"},
 {L"Roblox",L"RobloxPlayerBeta.exe",L"\\Roblox\\Versions\\"},
 {L"Minecraft Java Edition",L"javaw.exe",L"\\.minecraft\\runtime\\"},
 {L"Minecraft Bedrock Edition",L"Minecraft.Windows.exe",L"\\WindowsApps\\Microsoft.MinecraftUWP_"},
 {L"Minecraft Bedrock Edition",L"Minecraft.Windows.exe",L"\\XboxGames\\Minecraft for Windows\\"},
 {L"Grand Theft Auto V",L"GTA5.exe",L"\\Grand Theft Auto V\\"},
 {L"Grand Theft Auto V",L"GTA5.exe",L"\\GTAV\\"},
 {L"GTA V Enhanced",L"GTA5_Enhanced.exe",L"\\Grand Theft Auto V Enhanced\\"},
 {L"FiveM",L"FiveM_GTAProcess.exe",L"\\FiveM.app\\"},
 {L"Red Dead Redemption 2",L"RDR2.exe",L"\\Red Dead Redemption 2\\"},
 {L"Call of Duty (Warzone / Black Ops)",L"cod.exe",L"\\Call of Duty"},
 {L"Call of Duty (Warzone / Black Ops)",L"cod.exe",L"\\_retail_\\"},
 {L"Call of Duty Black Ops Cold War",L"BlackOpsColdWar.exe",L"\\Call of Duty Black Ops Cold War\\"},
 {L"Apex Legends",L"r5apex.exe",L"\\Apex Legends\\"},
 {L"Apex Legends",L"r5apex_dx12.exe",L"\\Apex Legends\\"},
 {L"League of Legends",L"League of Legends.exe",L"\\League of Legends\\Game\\"},
 {L"Dota 2",L"dota2.exe",L"\\dota 2 beta\\game\\"},
 {L"PUBG",L"TslGame.exe",L"\\TslGame\\Binaries\\Win64\\"},
 {L"Rainbow Six Siege",L"RainbowSix.exe",L"\\Tom Clancy's Rainbow Six Siege\\"},
 {L"Rainbow Six Siege",L"RainbowSix_DX11.exe",L"\\Tom Clancy's Rainbow Six Siege\\"},
 {L"Rocket League",L"RocketLeague.exe",L"\\RocketLeague\\Binaries\\Win64\\"},
 {L"Overwatch 2",L"Overwatch.exe",L"\\Overwatch\\"},
 {L"Overwatch 2",L"Overwatch.exe",L"\\Overwatch 2\\"},
 {L"Rust",L"RustClient.exe",L"\\Rust\\"},
 {L"Escape from Tarkov",L"EscapeFromTarkov.exe",L"\\EFT\\"},
 {L"Escape from Tarkov",L"EscapeFromTarkov.exe",L"\\Escape from Tarkov\\"},
 {L"Marvel Rivals",L"Marvel-Win64-Shipping.exe",L"\\Marvel\\Binaries\\Win64\\"},
 {L"Cyberpunk 2077",L"Cyberpunk2077.exe",L"\\Cyberpunk 2077\\bin\\x64\\"},
 {L"Forza Horizon 5",L"ForzaHorizon5.exe",L"\\ForzaHorizon5\\"},
 {L"Forza Horizon 5",L"ForzaHorizon5.exe",L"\\Forza Horizon 5\\"},
 {L"EA SPORTS FC 24",L"FC24.exe",L"\\EA SPORTS FC"},
 {L"EA SPORTS FC 25",L"FC25.exe",L"\\EA SPORTS FC"},
 {L"EA SPORTS FC 26",L"FC26.exe",L"\\EA SPORTS FC"},
 {L"Dead by Daylight",L"DeadByDaylight-Win64-Shipping.exe",L"\\DeadByDaylight\\Binaries\\"},
 {L"Battlefield 6",L"bf6.exe",L"\\Battlefield 6\\"},
 {L"Battlefield 2042",L"BF2042.exe",L"\\Battlefield 2042\\"},
 {L"Battlefield V",L"bfv.exe",L"\\Battlefield V\\"},
 {L"Genshin Impact",L"GenshinImpact.exe",L"\\Genshin Impact game\\"},
 {L"THE FINALS",L"Discovery.exe",L"\\Discovery\\Binaries\\Win64\\"},
 {L"THE FINALS",L"Discovery-e.exe",L"\\Discovery\\Binaries\\Win64\\"},
 {L"Assetto Corsa",L"acs.exe",L"\\assettocorsa\\"},
 {L"DayZ",L"DayZ_x64.exe",L"\\DayZ\\"},
 {L"ARK Survival Ascended",L"ArkAscended.exe",L"\\ShooterGame\\Binaries\\Win64\\"},
 {L"Terraria",L"Terraria.exe",L"\\Terraria\\"},
 {L"World of Warcraft",L"Wow.exe",L"\\World of Warcraft\\_retail_\\"},
 {L"Warframe",L"Warframe.x64.exe",L"\\Warframe\\"}
};
static W lowerAscii(W c){return c>=L'A'&&c<=L'Z'?c+32:c;}
static I startsFold(Str p,Str q){
 while(*q)if(lowerAscii(*p++)!=lowerAscii(*q++))return 0;
 return 1;
}
static I hasText(Str p,Str q){
 for(;*p;p++)if(startsFold(p,q))return 1;
 return 0;
}
static I fiveM(Str p){
 if(!startsFold(p,L"FiveM_b"))return 0;
 p+=7;Str start=p;
 while(*p>=L'0'&&*p<=L'9')p++;
 return p!=start&&!lstrcmpiW(p,L"_GTAProcess.exe");
}
static I knownImage(Str name){
 for(D i=0;i<COUNT(catalog);i++)if(!lstrcmpiW(name,catalog[i].image))return 1;
 return fiveM(name);
}
static Str detectTitle(Str path){
 Str n=leaf(path);
 for(D i=0;i<COUNT(catalog);i++)
  if(!lstrcmpiW(n,catalog[i].image)&&hasText(path,catalog[i].folder))return catalog[i].title;
 return fiveM(n)&&hasText(path,L"\\FiveM.app\\")?L"FiveM":0;
}
static I excludedBinary(Str path){
 Str n=leaf(path);
 static const Str deny[]={L"launcher",L"anticheat",L"anti-cheat",L"battleye",L"easyanti",L"_eac",L"_be.exe",L"vgc.exe",L"vgtray",L"vanguard",L"beservice",L"riotclient",L"steam.exe",L"steamwebhelper",L"battle.net",L"epicwebhelper",L"eadesktop",L"ubisoftconnect",L"upc.exe",L"gamingservices",L"pulse.exe",L"explorer.exe",L"faceit",L"eaanticheat",L"guard64",L"codcrashhandler"};
 for(D i=0;i<COUNT(deny);i++)if(hasText(n,deny[i]))return 1;
 return hasText(path,L"\\EasyAntiCheat")||hasText(path,L"\\BattlEye\\")||hasText(path,L"\\Riot Vanguard\\");
}
