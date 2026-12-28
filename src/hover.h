#pragma once
static I graphX=-1,monitorX=-1;
static void graphMouse(H w,I x,I y){
 I*pos=w==window?&graphX:&monitorX;
 I next=y>=4&&y<95&&x>=4?x:-1;
 if(*pos==next)return;
 if(next>=0&&*pos<0){
  struct {D size,flags;H target;D ms;} track={0};
  track.size=sizeof track;track.flags=2;track.target=w;
  if(!TrackMouseEvent(&track))return;
 }
 *pos=next;InvalidateRect(w,0,0);
}
static I chartX(I i,I w){return 5+(w-4)*(96-points+i)/95;}
static I chartY(I value){return 92-value*86/1000;}
static void chartOverlay(I w,I cursor){
 if(graphPaused()){
  I cx=w/2+4;
  box(cx-24,15,48,48,48,INK);box(cx-22,17,44,44,44,0x27282b);
  box(cx-10,27,7,24,4,INK);box(cx+3,27,7,24,4,INK);
  box(cx-32,65,64,21,5,0x27282b);label(cx-32,65,64,21,L"Paused",2,INK,1);return;
 }
 I i=sampleIndex(cursor,w,points);
 if(i<0)return;
 Sample*s=trend+i;I x=chartX(i,w),tw=minI(410,w-12);
 I left=x+12+tw<=w?x+12:maxI(8,x-12-tw);
 box(x,5,1,88,0,0xe1e4eb);
 if(s->cpu>=0)box(x-3,chartY(s->cpu)-3,7,7,7,GREEN);
 if(s->ram>=0)box(x-3,chartY(s->ram)-3,7,7,7,VIOLET);
 box(left,7,tw,84,6,0x66696e);box(left+1,8,tw-2,82,5,0x202126);
 W cpu[24],ram[24],gpu[24],resp[24]=L"-",line[512];
 meterText(cpu,s->cpu);meterText(ram,s->ram);meterText(gpu,s->gpu);
 if(s->resp>=0)fmt(resp,L"%d%%",s->resp);
 fmt(line,L"%02u:%02u:%02u    /    Active process with highest CPU",s->time.hour,s->time.minute,s->time.second);
 label(left+10,9,tw-20,18,line,5,MUTED,0);
 fmt(line,L"CPU  %ls      RAM  %ls",cpu,ram);label(left+10,27,tw-20,19,line,2,INK,0);
 fmt(line,L"UI RESP  %ls      GPU peak  %ls",resp,gpu);label(left+10,46,tw-20,19,line,0,INK,0);
 if(s->pid)fmt(line,L"%d%ls%02d%%   %ls  (%u%ls%ls)",s->topHundredths/100,decimalMark,s->topHundredths%100,s->name,s->pid,*s->user?L" • ":L"",s->user);
 else copy(line,L"No measurable active process");
 label(left+10,65,tw-20,22,line,2,GREEN,0);
}
static void fillCpu(I w){
 H brush=GetStockObject(18),prev=SelectObject(canvas,brush),pen=SelectObject(canvas,GetStockObject(8));
 SetDCBrushColor(canvas,rgb(0x304b27));
 Point path[98];I n=0;
 for(I i=0;i<=points;i++){
  if(i==points||trend[i].cpu<0){
   if(n>=3){path[n]=(Point){path[n-1].x,px(93)};Polygon(canvas,path,n+1);}
   n=0;continue;
  }
  I x=px(chartX(i,w));if(!n)path[n++]=(Point){x,px(93)};
  path[n++]=(Point){x,px(chartY(trend[i].cpu))};
 }
 SelectObject(canvas,pen);SelectObject(canvas,prev);
}
