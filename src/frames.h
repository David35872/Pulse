#pragma once
#define FRAME_LIMIT 120000
typedef struct {D fps,low,avg,p99,spikes,frames;U span;} Scores;
typedef struct {
 char line[4096];D used,pid,frames[FRAME_LIMIT],count,spikes;
 U total,chain;I header,idCol,msCol,chainCol,invalid;
 D other,peak,rolling,windowCount;U windowTime;
} Frames;
static I equivalent(const char*a,const char*b){
 while(*a&&*a==*b){a++;b++;}
 return *a==*b;
}
static U readNumber(const char*s,I ms){
 U v=0;D scale=1000,base=10;
 if(!ms&&s[0]=='0'&&(s[1]=='x'||s[1]=='X')){base=16;s+=2;}
 if(!*s)return 0;
 while(*s){
  if(ms&&*s=='.'&&scale==1000){v*=1000;scale=100;s++;continue;}
  D d=*s>='0'&&*s<='9'?(D)(*s-'0'):*s>='A'&&*s<='F'?(D)(*s-'A'+10):*s>='a'&&*s<='f'?(D)(*s-'a'+10):16;
  if(d>=base||v>((U)-1-d)/base)return 0;
  if(!ms||scale==1000){v=v*base+d;if(ms&&v>60000)return 0;}
  else if(scale){v+=d*scale;scale/=10;}
  s++;
 }
 return ms&&scale==1000?v*1000:v;
}
static void parseFrame(Frames*f){
 char*cols[128],*s=f->line;I n=0;
 while(n<128){
  while(*s==' '||*s=='\t')s++;
  I quoted=*s=='"';if(quoted)s++;
  cols[n++]=s;
  if(quoted){
   while(*s&&*s!='"')s++;
   if(!*s)return;
   *s++=0;
   if(*s&&*s!=',')return;
  }else while(*s&&*s!=',')s++;
  if(!*s)break;
  *s++=0;
 }
 for(I i=0;i<n;i++){
  char*end=cols[i];while(*end)end++;
  while(end>cols[i]&&(end[-1]==' '||end[-1]=='\t'))*--end=0;
 }
 if(!f->header){
  f->idCol=f->msCol=f->chainCol=-1;
  for(I i=0;i<n;i++){
   if(equivalent(cols[i],"ProcessID"))f->idCol=i;
   if(equivalent(cols[i],"msBetweenPresents")||equivalent(cols[i],"MsBetweenPresents"))f->msCol=i;
   if(equivalent(cols[i],"SwapChainAddress"))f->chainCol=i;
  }
  f->header=f->idCol>=0&&f->msCol>=0&&f->chainCol>=0;return;
 }
 if(f->idCol>=n||f->msCol>=n||f->chainCol>=n||readNumber(cols[f->idCol],0)!=f->pid)return;
 U time=readNumber(cols[f->msCol],1),chain=readNumber(cols[f->chainCol],0);
 if(!chain||!time||time>60000000)return;
 if(!f->chain)f->chain=chain;
 if(chain!=f->chain){f->other++;return;}
 if(f->count>=FRAME_LIMIT){f->invalid=1;return;}
 if(time>=33334&&(f->count<30||time*f->count>2*f->total)){
  f->spikes++;if(time>f->peak)f->peak=(D)time;
 }
 f->frames[f->count++]=(D)time;f->total+=time;f->windowTime+=time;f->windowCount++;
 if(f->windowTime>=500000){
  f->rolling=(D)(10000000ull*f->windowCount/f->windowTime);f->windowTime=0;f->windowCount=0;
 }
}
static void feedFrames(Frames*f,const char*data,D size){
 for(D i=0;i<size;i++){
  if(data[i]=='\n'){f->line[f->used]=0;parseFrame(f);f->used=0;}
  else if(data[i]!='\r'){
   if(!data[i]||f->used+1>=COUNT(f->line)){f->invalid=1;return;}
   f->line[f->used++]=data[i];
  }
 }
}
static I compareFrames(const void*a,const void*b){return (I)*(const D*)a-(I)*(const D*)b;}
static I summarize(Frames*f,Scores*out){
 if(f->used)feedFrames(f,"\n",1);
 if(f->invalid||f->count<100||f->total<25000000||f->total>35000000||f->other>f->count/10)return 0;
 D n=f->count,slow=(n+99)/100;U tail=0;
 qsort(f->frames,n,sizeof(D),compareFrames);
 for(D i=n-slow;i<n;i++)tail+=f->frames[i];
 out->fps=(D)((10000000ull*n+f->total/2)/f->total);
 out->low=(D)((10000000ull*slow+tail/2)/tail);
 out->avg=(D)(f->total/n);out->p99=f->frames[(99*n+99)/100-1];
 out->spikes=f->spikes;out->span=f->total;out->frames=n;return 1;
}
static I improves(Scores a,Scores b){
 return a.fps*100ull>=b.fps*99ull&&a.low*100ull>=b.low*99ull&&a.p99*100ull<=b.p99*103ull&&a.spikes<=b.spikes+1&&
 (a.fps*100ull>b.fps*103ull||a.low*100ull>b.low*103ull);
}
