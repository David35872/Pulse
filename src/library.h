#pragma once
typedef struct {D attr,times[6],hi,lo,reserved[2];W name[260],shortName[14];} FindData;
_Static_assert(sizeof(FindData)==592,"WIN32_FIND_DATAW");
typedef struct {W path[PATHLEN];D store;} GameFolder;
typedef struct {GameFolder*items;D n,store;I limit;} Listing;
static I localFolder(Str path){
 if(!executablePath(path)||path[0]==L'\\'||hasText(path,L"\\Windows\\"))return 0;
 W root[]={path[0],L':',L'\\',0};
 if(GetDriveTypeW(root)!=3)return 0;
 D a=GetFileAttributesW(path);return (a&0x410)==16;
}
static void addFolder(Listing*l,Str path){
 if(l->n>=1024){l->limit=1;return;}
 if(lstrlenW(path)>=PATHLEN-1||!localFolder(path))return;
 for(D i=0;i<l->n;i++)if(!lstrcmpiW(l->items[i].path,path))return;
 GameFolder*g=l->items+l->n++;copy(g->path,path);g->store=l->store;
}
static void scanFolders(Listing*l,Str dir){
 if(lstrlenW(dir)>PATHLEN-264||!localFolder(dir))return;
 W glob[PATHLEN];fmt(glob,L"%ls\\*",dir);
 FindData d;H find=FindFirstFileW(glob,&d);if(find==BAD)return;
 do{
  if((d.attr&0x410)!=16||d.name[0]==L'.'||!lstrcmpiW(d.name,L"Steamworks Shared")||!lstrcmpiW(d.name,L"Launcher"))continue;
  W file[PATHLEN];fmt(file,L"%ls\\%ls",dir,d.name);addFolder(l,file);
 }while(!l->limit&&FindNextFileW(find,&d));
 FindClose(find);
}
static void readLocations(Listing*l,Str file,Str key,Str suffix){
 H h=CreateFileW(file,0x80000000,7,0,3,0x80,0);if(h==BAD)return;
 D high=0,n=GetFileSize(h,&high),got=0;
 if(high||!n||n>1048576){CloseHandle(h);return;}
 char*bytes=calloc(n+1,1);W*txt=calloc(n+1,sizeof(W));
 if(bytes&&txt&&ReadFile(h,bytes,n,&got,0)&&got==n&&MultiByteToWideChar(65001,8,bytes,n,txt,n)){
  W*p=txt;D found=0;
  while((p=wcsstr(p,key))&&found++<64){
   p+=lstrlenW(key);
   while(*p==L' '||*p==L'\t'||*p==L':')p++;
   if(*p!=L'"')continue;
   p++;W path[PATHLEN],dir[PATHLEN];D pos=0;
   while(*p&&*p!=L'"'&&pos<PATHLEN-40){
    if(*p==L'\\'&&p[1]==L'\\')p++;
    path[pos++]=*p++;
   }
   if(*p!=L'"')break;
   path[pos]=0;p++;
   if(!*suffix)addFolder(l,path);
   else{fmt(dir,L"%ls%ls",path,suffix);scanFolders(l,dir);}
  }
 }
 free(txt);free(bytes);CloseHandle(h);
}
static void steamFolders(Listing*l){
 W root[512]={0},file[PATHLEN];D len=sizeof root;
 if(!RegGetValueW(HKCU,L"Software\\Valve\\Steam",L"SteamPath",2,0,root,&len)){
  for(W*p=root;*p;p++)if(*p==L'/')*p=L'\\';
  if(localFolder(root)){
   fmt(file,L"%ls\\steamapps\\common",root);scanFolders(l,file);
   fmt(file,L"%ls\\steamapps\\libraryfolders.vdf",root);
   readLocations(l,file,L"\"path\"",L"\\steamapps\\common");
  }
 }
}
static void epicFolders(Listing*l){
 W data[260],path[PATHLEN],dir[512];if(SHGetFolderPathW(0,35,0,0,data))return;
 fmt(dir,L"%ls\\Epic\\EpicGamesLauncher\\Data\\Manifests",data);
 if(!localFolder(dir))return;
 fmt(path,L"%ls\\*.item",dir);FindData d;
 H f=FindFirstFileW(path,&d);if(f==BAD)return;
 D i=0;
 do{
  if(d.attr&0x410)continue;
  fmt(path,L"%ls\\%ls",dir,d.name);readLocations(l,path,L"\"InstallLocation\"",L"");
 }while(++i<1024&&FindNextFileW(f,&d));
 FindClose(f);
}
static void libraryItem(H m,D id,Str name,Str path){
 MenuText*before=menuHead;item(m,id,name,0,0);
 if(menuHead!=before){
  struct {H icon;I index;D attr;W display[260],type[80];} info={0};
  if(SHGetFileInfoW(path,0,&info,sizeof info,0x101))menuHead->icon=info.icon;
 }
}
static I orderFolders(const void*a,const void*b){return lstrcmpiW(leaf(((GameFolder*)a)->path),leaf(((GameFolder*)b)->path));}
static void gameLibrary(void){
 static const Str stores[]={L"Steam",L"Epic Games",L"Xbox",L"EA",L"Ubisoft",L"Saved profiles"};
 static const Str roots[][4]={
  {L"SteamLibrary\\steamapps\\common",L"Steam\\steamapps\\common",L"Program Files (x86)\\Steam\\steamapps\\common",0},
  {L"Epic Games",L"EpicGames",L"Program Files\\Epic Games",0},
  {L"XboxGames",0},{L"EA Games",L"Program Files\\EA Games",L"Program Files (x86)\\Origin Games",0},
  {L"Ubisoft\\games",L"Program Files (x86)\\Ubisoft\\Ubisoft Game Launcher\\games",0}
 };
 H m=menu();
 for(I j=0;j<6;j++)item(m,1+j,stores[j],0,0);
 divider(m);item(m,7,L"Choose game executable...",0,0);
 I choice=popup(m);if(!choice)return;
 Target t={0};
 if(choice==7){addGame(&t,1);return;}
 if(choice==6){
  H saved=menu();I found=0;
  for(D i=0;i<options.count;i++){
   Profile*p=&options.entries[i];if(!p->mode)continue;
   Str path=p->custom.path;W labelText[300];fmt(labelText,L"%.100ls    /    %ls",leaf(path),profileNames[p->mode]);
   if(*path!=L'\\'&&GetFileAttributesW(path)!=0xffffffffu)libraryItem(saved,i+1,labelText,path);
   else item(saved,i+1,labelText,0,0);
   found++;
  }
  if(!found)item(saved,0,L"No saved game profiles",0,1);
  I id=popup(saved);if(id>0&&(D)id<=options.count){
   copy(t.path,options.entries[id-1].custom.path);if(ask(window,t.path))gameAction(t.path,popup(gameItems(t.path)));
  }
  return;
 }
 Listing l={0};l.store=choice-1;l.items=calloc(1024,sizeof(GameFolder));if(!l.items)return;
 if(choice==1)steamFolders(&l);
 if(choice==2){
  W user[260],dir[512];
  if(!SHGetFolderPathW(0,40,0,0,user)){fmt(dir,L"%ls\\Epic Games",user);scanFolders(&l,dir);}
  epicFolders(&l);
 }
 for(W c=L'A';c<=L'Z';c++){
  W root[]={c,L':',L'\\',0};if(GetDriveTypeW(root)!=3)continue;
  for(D j=0;j<4&&roots[l.store][j];j++){
   W dir[PATHLEN];fmt(dir,L"%ls%ls",root,roots[l.store][j]);scanFolders(&l,dir);
  }
 }
 qsort(l.items,l.n,sizeof(GameFolder),orderFolders);
 D pageAt=0;
 for(;;){
  H list=menu();W cap[180];fmt(cap,L"%ls    /    %u folders%ls",stores[l.store],l.n,l.limit?L" (limit)":L"");
  item(list,0,cap,0,1);item(list,2000,L"Browse other location...",0,0);
  if(pageAt)item(list,2001,L"Previous page",0,0);
  for(D i=pageAt;i<l.n&&i<pageAt+20;i++){
   Str path=l.items[i].path;W labelText[320];fmt(labelText,L"%.250ls   (%lc:)",leaf(path),path[0]);
   libraryItem(list,i+1,labelText,path);
  }
  if(l.n>pageAt+20)item(list,2002,L"Next page",0,0);
  I id=popup(list);
  if(id==2001){pageAt-=20;continue;}
  if(id==2002){pageAt+=20;continue;}
  if(id==2000||(id>0&&(D)id<=l.n)){
   pickerDirectory=id==2000?0:l.items[id-1].path;
   addGame(&t,1);pickerDirectory=0;
  }
  break;
 }
 free(l.items);
}
