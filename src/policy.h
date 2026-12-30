#pragma once
#include "catalog.h"
enum {AUTO_GAME,BALANCED_GAME,PERF_GAME,CUSTOM_GAME,NO_GAME};
typedef struct {Rule custom; D excluded,mode,power;} Profile;
typedef struct {
 D magic,checksum,balance,pressure,share,delay,cooldown;
 D optimize,detect,protect,restore,notify,performancePower,count;
 Profile entries[256];
} Options;
static Options options,draft;
static void defaults(Options*o){
 zero(*o);o->magic=0x104c5350;o->pressure=85;o->share=15;o->delay=5;o->cooldown=30;
 o->detect=3;o->protect=o->restore=o->notify=1;
}
static D optionSize(const Options*o){return (D)(offsetof(Options,entries)+sizeof(Profile)*o->count);}
static D optionHash(const Options*o){return hashBytes(&o->balance,optionSize(o)-offsetof(Options,balance));}
static I validOptions(const Options*o,D bytes){
 if(bytes<offsetof(Options,entries)||o->magic!=0x104c5350||o->count>COUNT(o->entries)||bytes!=optionSize(o)||optionHash(o)!=o->checksum)return 0;
 if(o->detect>3||(o->balance|o->optimize|o->protect|o->restore|o->notify|o->performancePower)>1||
    o->pressure<50||o->pressure>100||o->share<1||o->share>100||!o->delay||o->delay>60||o->cooldown<5||o->cooldown>600)return 0;
 for(D i=0;i<o->count;i++){
  const Profile*p=o->entries+i;const Rule*r=&p->custom;
  if(r->path[PATHLEN-1]||!executablePath(r->path)||p->mode>NO_GAME||p->excluded>1||p->power>1||r->value[CPU]==1)return 0;
  for(D k=0;k<NK;k++)if(r->value[k]>levels[k])return 0;
  if(r->value[AFF]&&!validAffinity(&r->affinity,r->affLayout))return 0;
  for(D j=0;j<i;j++)if(samePath(o->entries[j].custom.path,r->path))return 0;
 }
 return 1;
}
static Profile*profile(Options*o,Str path){
 for(D i=0;i<o->count;i++)if(samePath(o->entries[i].custom.path,path))return o->entries+i;
 return 0;
}
static D gameMode(const Options*o,const Profile*p,Str detected){
 D mode=p?p->mode:0;
 if(mode==NO_GAME)return 0;
 return mode?mode:((o->detect&1)&&detected?PERF_GAME:0);
}
static D upgradeBalanced(Options*o,I apply){
 D n=0;
 for(D i=0;i<o->count;i++)if(o->entries[i].mode==BALANCED_GAME){
  n++;if(apply)o->entries[i].mode=PERF_GAME;
 }
 return n;
}
static void preset(D mode,Rule*r,const Profile*p){
 zero(*r);
 if(mode==CUSTOM_GAME&&p)*r=p->custom;
 if(mode==BALANCED_GAME||mode==PERF_GAME){
  r->value[CPU]=mode==BALANCED_GAME?3:2;r->value[MEM]=1;
  if(mode==PERF_GAME){r->value[GPU]=1;r->value[ECO]=2;r->value[BOOST]=1;}
 }
}
static I pressureState(const Options*o,D load,I usage,I active){
 if(usage<0)return -1;
 if(load>=o->pressure&&usage>=(I)o->share*100)return 1;
 if(active&&load+8>=o->pressure&&usage>=(I)o->share*70)return 0;
 return -1;
}
