#include <assert.h>
#include <stdio.h>
typedef int I;
typedef unsigned D;
static I height,bodyY;
static D events;
typedef struct {D pid;unsigned long long birth;} Event;
typedef unsigned long long U;
static Event history[200];
static I maxI(I a,I b){return a>b?a:b;}
static I minI(I a,I b){return a<b?a:b;}
#include "../src/logpane.h"
int main(void){
 for(bodyY=83;bodyY<=179;bodyY+=96)
 for(height=450;height<3000;height+=41)
 for(logHeight=-50;logHeight<3200;logHeight+=37){
  events=500;logScroll=999;layoutLog();
  assert(logTop()>=bodyY+66&&logRows>=1);
  assert(splitter(logTop())&&!splitter(logTop()+26));
  assert(logTop()+48+22*logRows<=height-25);
  assert(logScroll==logMax&&logScroll+logRows==200);
  assert(logTrack+logThumb==logTop()+48+22*logRows);
 }
 height=710;bodyY=179;logHeight=96;logScroll=0;events=0;layoutLog();
 assert(logRows==2&&!logMax);
 events=30;layoutLog();logScroll=5;events++;layoutLog();assert(logScroll==6);
 events=0;layoutLog();assert(!logScroll&&!logMax);
 events=4;history[0]=(Event){17,8};history[1]=(Event){17,9};history[2]=(Event){17,8};filterLog(17,8);layoutLog();assert(logCount==2&&logIds[0]==3&&logIds[1]==1);hideLog=1;assert(logTop()==height-25&&!splitter(logTop()));
 puts("PASS - log splitter, scrolling, ring buffer and resizing");
}
