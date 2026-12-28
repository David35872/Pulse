#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned int D;
typedef int I;
typedef unsigned long long U;
typedef unsigned short W;
typedef struct {W hour;} Time;
typedef struct {D pid;U birth;I visible,cpu100;} Row;
#include "../src/history.h"
int main(void){
 Row r[]={{5,1,0,9900},{8,2,1,410},{7,3,1,1498},{6,4,1,-1}};
 assert(activeLeader(r,4)==&r[2]);
 r[1].cpu100=1498;assert(activeLeader(r,4)==&r[2]);
 r[2].visible=0;assert(activeLeader(r,4)==&r[1]);
 r[1].cpu100=0;assert(!activeLeader(r,4));
 assert(!graphPaused());Sample s={0};
 processMenu=1;rememberSample(&s);assert(points==0);
 frozen=1;processMenu=0;rememberSample(&s);assert(points==0);
 frozen=0;for(int i=1;i<=110;i++){s.pid=i;rememberSample(&s);}
 assert(points==96&&trend[0].pid==15&&trend[95].pid==110);
 processMenu=1;rememberSample(&s);assert(trend[0].pid==15);
 processMenu=0;rememberSample(&s);assert(trend[0].pid==16);
 assert(sampleIndex(6,900,0)==-1&&sampleIndex(901,900,96)==95);
 for(int n=1;n<=96;n++)for(int w=300;w<=4096;w+=81)
  for(int j=0;j<n;j++)assert(sampleIndex(5+(w-4)*(96-n+j)/95,w,n)==j);
 assert(responsiveness(750,750)==100&&responsiveness(1500,750)==50&&responsiveness(0,750)<0);
 assert(uiResponse==-1);
 puts("PASS - visible leaders, historical points, graph pause/resume, timing and ring rollover");
}
