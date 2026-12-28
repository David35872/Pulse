#pragma once
#define MAXCPU 4096
#define MAXRULE 512
#define PATHLEN 1024
enum {CPU, AFF, IO, GPU, MEM, ECO, SETS, BOOST, NK};
typedef struct {U bits[MAXCPU/64];} Mask;
typedef struct {
 W path[PATHLEN];D value[NK];Mask affinity,sets;D affLayout,setLayout;
} Rule;
typedef struct {D magic,version,count,checksum;Rule rule[MAXRULE];} Store;
#define MAGIC 0x45534c50u
static const D levels[NK]={6,1,4,5,5,2,1,2};
static I has(const Mask*m,D i){return i<MAXCPU&&((m->bits[i/64]>>(i%64))&1);}
static void flip(Mask*m,D i){if(i<MAXCPU)m->bits[i/64]^=(U)1<<(i%64);}
static D total(const Mask*m){D n=0;for(D i=0;i<MAXCPU/64;i++)for(U b=m->bits[i];b;b&=b-1)n++;return n;}
static D hashBytes(const void*bytes,D size){
 const B*p=bytes;D h=2166136261u;
 while(size--){h^=*p++;h*=16777619u;}return h;
}
static D used(const Store*s){return (D)(offsetof(Store,rule)+sizeof(Rule)*s->count);}
static void seal(Store*s){
 s->magic=MAGIC;s->version=1;s->checksum=hashBytes(s->rule,(D)(s->count*sizeof(Rule)));
}
static D fields(const Rule*r){D n=0;for(I i=0;i<NK;i++)n+=!!r->value[i];return n;}
static I samePath(Str a,Str b){
 while(*a&&*a==*b){a++;b++;}
 return *a==*b;
}
static I validAffinity(const Mask*m,D cpus){
 if(!cpus||cpus>64||!m->bits[0])return 0;
 if(cpus<64&&(m->bits[0]>>cpus))return 0;
 for(D i=1;i<MAXCPU/64;i++)if(m->bits[i])return 0;
 return 1;
}
static I executablePath(Str path){
 I drive=((path[0]>=L'a'&&path[0]<=L'z')||(path[0]>=L'A'&&path[0]<=L'Z'))&&path[1]==L':'&&path[2]==L'\\';
 I unc=path[0]==L'\\'&&path[1]==L'\\';
 if(!drive&&!unc)return 0;
 if(unc&&(path[2]==L'.'||path[2]==L'?'||path[2]==L'\\'))return 0;
 D i=0;
 while(path[i]){if(path[i]<32||path[i]==L'"'||path[i]==L'|'||path[i]==L'?'||path[i]==L'*'||path[i]==L'/'||path[i]==L'<'||path[i]==L'>'||(path[i]==L':'&&(!drive||i!=1)))return 0;
  if(path[i]==L'\\'&&path[i+1]==L'.'&&(path[i+2]==L'\\'||(path[i+2]==L'.'&&path[i+3]==L'\\')))return 0;
  i++;}
 return i>3&&path[i-1]!=L'\\';
}
static I validStore(const Store*s,D bytes){
 if(bytes<offsetof(Store,rule)||s->magic!=MAGIC||s->version!=1||s->count>MAXRULE||used(s)!=bytes)return 0;
 if(hashBytes(s->rule,(D)(bytes- offsetof(Store,rule)))!=s->checksum)return 0;
 for(D j=0;j<s->count;j++){
  const Rule*r=&s->rule[j];
  if(!r->path[0]||r->path[PATHLEN-1]||!executablePath(r->path)||!fields(r))return 0;
  for(D i=0;i<NK;i++)if(r->value[i]>levels[i])return 0;
  if(r->value[AFF]&&!validAffinity(&r->affinity,r->affLayout))return 0;
  for(D k=0;k<j;k++)if(samePath(s->rule[k].path,r->path))return 0;
 }
 return 1;
}
static I lookup(const Store*s,Str path){
 for(D i=0;i<s->count;i++)if(samePath(s->rule[i].path,path))return (I)i;
 return -1;
}
static I update(Store*s,const Rule*r){
 I idx=lookup(s,r->path);
 if(!fields(r)){
  if(idx>=0){s->count--;s->rule[idx]=s->rule[s->count];}
 }else{
  if(idx<0){if(s->count>=MAXRULE)return 0;idx=(I)s->count++;}
  s->rule[idx]=*r;
 }
 seal(s);return validStore(s,used(s));
}
static I sameInstance(D a,U ta,D b,U tb){return a==b&&ta&&ta==tb;}
static Str gpuToken(Str input,Str end){
  Str p=input;while(p<end&&(*p==L' '||*p==L'\t'))p++;
  Str key=L"GpuPreference=";
  while(*key&&p<end){W a=*p++,b=*key;
   if(a>=L'A'&&a<=L'Z')a+=32;
   if(b>=L'A'&&b<=L'Z')b+=32;
   if(a!=b)break;
   key++;
  }
  return *key?0:p;
}
static I gpuChoice(Str input){
 I choice=0;
 while(*input){
  Str end=input;while(*end&&*end!=L';')end++;
  Str p=gpuToken(input,end);
  if(p){
   while(p<end&&(*p==L' '||*p==L'\t'))p++;
   if(choice||p==end||*p<L'0'||*p>L'2')return -1;
   choice=*p++-L'0'+1;
   while(p<end&&(*p==L' '||*p==L'\t'))p++;
   if(p!=end)return -1;
  }
  input=*end?end+1:end;
 }
 return choice;
}
static I gpuString(Str input,I mode,W*out,D capacity){
 D pos=0;
 if(mode<0||mode>3||capacity<20)return 0;
 while(*input){
  Str end=input;while(*end&&*end!=L';')end++;
  Str next=*end?end+1:end;
  if(!gpuToken(input,end)){
   if(pos+(U)(next-input)>=capacity)return 0;
   while(input<next)out[pos++]=*input++;
  }
  input=next;
 }
 if(mode){
  if(pos+18>=capacity)return 0;
  if(pos&&out[pos-1]!=L';')out[pos++]=L';';
  Str token=L"GpuPreference=";
  while(*token)out[pos++]=*token++;
  out[pos++]=(W)(L'0'+mode-1);out[pos++]=L';';
 }
 out[pos]=0;return 1;
}
