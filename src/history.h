#pragma once
typedef struct {
 I cpu,ram,gpu,marker,resp,topHundredths;
 D pid;Time time;W name[260],user[96];
} Sample;
static Sample trend[96];
static I points,frozen,processMenu,uiResponse=-1;
static I graphPaused(void){return frozen||processMenu;}
static I responsiveness(U elapsed,D expected){
 if(!elapsed||!expected||elapsed>60000)return -1;
 return elapsed<=expected?100:(I)((100ULL*expected+elapsed/2)/elapsed);
}
static I sampleIndex(I x,I span,I n){
 if(span<5||n<1||n>96||x<4||x>=span+4)return -1;
 I i=((x-5)*95+(span-4)/2)/(span-4)-(96-n);
 return i<0?0:i>=n?n-1:i;
}
static Row* activeLeader(Row*list,D n){
 Row*best=0;
 for(D i=0;i<n;i++){
  Row*r=list+i;
  if(!r->visible||!r->pid||!r->birth||r->cpu100<=0)continue;
  if(!best||r->cpu100>best->cpu100||(r->cpu100==best->cpu100&&r->pid<best->pid))best=r;
 }
 return best;
}
static void rememberSample(const Sample*s){
 if(graphPaused())return;
 if(points==96){memmove(trend,trend+1,95*sizeof(Sample));points--;}
 trend[points++]=*s;
}
