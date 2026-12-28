#pragma once
static I hideLog;
static I logHeight=96,logScroll,logRows,logMax,logThumb,logTrack;
static D logSeen,logSelection,logPid,logIds[200];static U logBirth;
static I logCount;
static void filterLog(D pid,U born){
 logPid=pid;logBirth=born;logSelection=logSeen=0;logScroll=0;hideLog=0;
}
static I boundedLog(I requested){
 return maxI(70,minI(requested,height-25-bodyY-66));
}
static I logTop(void){return height-25-(hideLog?0:boundedLog(logHeight));}
static I splitter(I y){return !hideLog&&y>=logTop()&&y<logTop()+26;}
static void layoutLog(void){
 I total=0,added=0;
 for(D i=0;i<events&&i<200;i++){
  D id=events-i;Event*e=&history[(id-1)%200];
  if(logPid&&(e->pid!=logPid||e->birth!=logBirth))continue;
  if(id>logSeen)added++;
  logIds[total++]=id;
 }
 logCount=total;
 if(events<logSeen||!events)logScroll=logSelection=0;
 else if(logScroll)logScroll+=added;
 logSeen=events;
 logRows=maxI(1,(boundedLog(logHeight)-48)/22);
 logMax=maxI(0,total-logRows);
 logScroll=minI(logMax,maxI(0,logScroll));
 I span=22*logRows;
 logThumb=logMax?maxI(14,span*logRows/total):span;
 logTrack=logTop()+48+(logMax?(span-logThumb)*logScroll/logMax:0);
}
