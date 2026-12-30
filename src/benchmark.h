#pragma once
#include "frames.h"
typedef struct {D size;H descriptor;I inherit;} Inherit;
typedef struct {D size;H reserved,desktop,title;D x,y,w,h,cols,lines,attr,flags;S show,cb;H data,input,output,error;} StartInfo;
_Static_assert(sizeof(StartInfo)==104&&offsetof(StartInfo,output)==88,"STARTUPINFOW layout");
typedef struct {
 H child,pipe,handle;Target target;Frames data;
 D phase,done,initial,trial,seen;I tuning,cancel,live;
 U start,report,lastData;Scores score[3];D priority[3];
} Capture;
static Capture bench;
#include "presentmon.h"
static I targetEnded(void){
 D code;return GetExitCodeProcess(bench.handle,&code)&&code!=259;
}
static I restoreCapture(void){
 if(!bench.trial)return 1;
 Rule current={0};D rc=0;
 if(!targetEnded()){
  rc=captureValue(bench.handle,CPU,&current);
  if(!rc&&current.value[CPU]==bench.trial){
   current.value[CPU]=bench.initial;rc=applySetting(bench.handle,CPU,&current);
   if(!rc)autoEvent(&bench.target,L"AutoTune restored the original CPU priority.",0);
  }else if(!rc)record(L"CPU priority changed elsewhere. Left untouched.",0);
 }
 if(rc){autoEvent(&bench.target,L"AutoTune restore failed. Check Current CPU priority.",rc);return 0;}
 bench.trial=0;return 1;
}
static void releaseCapture(void){
 H stopping=0;
 if(bench.child&&WaitForSingleObject(bench.child,0)==258){
  W cmd[1400],sys[260];StartInfo si={0};si.size=sizeof si;
  struct {H process,thread;D pid,tid;} pi={0};
  fmt(cmd,L"\"%ls\" --session_name Pulse%u_%llu --terminate_existing_session",presentMon,myPid,bench.start);
  D n=GetSystemDirectoryW(sys,COUNT(sys));
  if(n&&n<COUNT(sys)&&CreateProcessW(presentMon,cmd,0,0,0,0x08000000,0,sys,&si,&pi)){
   CloseHandle(pi.thread);stopping=pi.process;
  }else record(L"PresentMon stop request failed. The time limit still applies.",1);
 }
 if(bench.pipe)CloseHandle(bench.pipe);
 if(stopping){
  CloseHandle(stopping);
  if(WaitForSingleObject(bench.child,750)==258)record(L"PresentMon is still stopping. The time limit remains active.",0);
 }
 if(bench.child)CloseHandle(bench.child);
 if(bench.handle)CloseHandle(bench.handle);
 bench.child=bench.pipe=bench.handle=0;bench.trial=0;KillTimer(window,11);
}
static void cancelCapture(void){
 if(!bench.child)return;
 if(!restoreCapture())warn(window,L"CPU priority could not be restored. Check the game in Task Manager.");
 releaseCapture();record(L"Capture cancelled. Requested PresentMon session stop.",0);
}
static void showScores(void){
 W text[2400],line[350];D best=0;
 if(!bench.done){warn(window,L"No completed captures yet.");return;}
 fmt(text,L"%ls   /   30-second captures\n\n",leaf(bench.target.path));
 for(D i=0;i<bench.done;i++){
  Scores s=bench.score[i];
  fmt(line,L"%ls    %ls\n%u.%u FPS   /   1%% low %u.%u FPS   /   %u.%02u ms average   /   %u.%02u ms P99   /   %u spikes\n\n",
   i?(bench.tuning?L"Trial":L"After"):L"Before",labels[CPU][bench.priority[i]-1],s.fps/10,s.fps%10,s.low/10,s.low%10,s.avg/1000,s.avg%1000/10,s.p99/1000,s.p99%1000/10,s.spikes);
  lstrcpynW(text+lstrlenW(text),line,COUNT(text)-lstrlenW(text));
  if(i&&improves(s,bench.score[best])&&improves(s,bench.score[0]))best=i;
 }
 if(bench.tuning&&bench.done==3)fmt(line,L"Recommendation   %ls\nConfirm with repeated runs. No change was saved.",best?labels[CPU][bench.priority[best]-1]:L"Keep the original settings");
 else if(bench.tuning)copy(line,L"Repeat the same scene using Tools > Run next AutoTune trial.");
 else copy(line,bench.done==1?L"Change one setting, then choose Tools > Capture After.":L"Repeat under the same conditions before drawing conclusions.");
 lstrcpynW(text+lstrlenW(text),line,COUNT(text)-lstrlenW(text));
 MessageBoxW(window,text,L"Pulse  /  Benchmark results",64);
}
static void captureTick(void){
 if(!bench.child)return;
 U now=GetTickCount64();Frames*f=&bench.data;
 D code=1;I ended=WaitForSingleObject(bench.child,0)==0;
 if(ended)GetExitCodeProcess(bench.child,&code);
 if(targetEnded()||now-bench.start>(bench.live?620000u:50000u))bench.cancel=1;
 if(!bench.cancel&&bench.tuning){
  Rule c={0};
  if(captureValue(bench.handle,CPU,&c)||c.value[CPU]!=bench.priority[bench.phase])bench.cancel=1;
 }
 char block[16384];
 for(D i=0;i<64;i++){
  D n=0,got=0;
  if(!PeekNamedPipe(bench.pipe,0,0,0,&n,0)||!n)break;
  if(!ReadFile(bench.pipe,block,n<sizeof block?n:sizeof block,&got,0)||!got){bench.cancel=1;break;}
  if(bench.live&&f->count>FRAME_LIMIT-20000){f->total=0;f->count=f->other=0;}
  D countBefore=f->count;feedFrames(f,block,got);if(countBefore!=f->count)bench.lastData=now;
 }
 if(f->spikes>bench.seen&&(ended||now-bench.report>=1000)){
  Row*leader=0;
  for(D i=0;i<nr;i++)if(rows[i].pid>4&&rows[i].pid!=bench.target.pid&&rows[i].cpu100>0&&(!leader||rows[i].cpu100>leader->cpu100))leader=rows+i;
  W msg[340];fmt(msg,L"%u new slow frames, peak %u.%u ms. Other CPU leader at readout: %.110ls (correlation only).",f->spikes-bench.seen,f->peak/1000,f->peak%1000/100,leader?leader->name:L"unavailable");
  autoEvent(&bench.target,msg,0);bench.seen=f->spikes;bench.report=now;f->peak=0;
 }
 if(bench.live&&now-bench.start>20000&&(!bench.lastData||f->other>f->count/10))bench.cancel=1;
 if(!ended&&!bench.cancel&&!f->invalid)return;
 if(ended&&code){
  W msg[300];
  if(code==6)copy(msg,L"PresentMon could not start a Windows trace. Check permissions and other active trace sessions.");
  else fmt(msg,L"PresentMon stopped with exit code %u.",code);
  autoEvent(&bench.target,msg,code);
 }
 if(bench.live){
  I valid=!f->invalid&&bench.lastData&&f->other<=f->count/10&&(!code||targetEnded());
  releaseCapture();record(valid?L"Live FPS session ended.":L"Live FPS unavailable. Check the selected game and Windows trace permissions.",!valid);return;
 }
 I restored=restoreCapture();
 I success=restored&&!bench.cancel&&!code&&summarize(f,&bench.score[bench.phase]);
 releaseCapture();
 if(!success){
  record(L"Capture incomplete. Check the game, Windows trace permissions and swap chains.",1);
  if(!restored)warn(window,L"Could not restore CPU priority. Check the selected game.");
  return;
 }
 bench.done=bench.phase+1;
 Scores s=bench.score[bench.phase];W msg[160];fmt(msg,L"Capture complete. %u.%u FPS / 1%% low %u.%u FPS / %u spikes. See Tools > Results.",s.fps/10,s.fps%10,s.low/10,s.low%10,s.spikes);
 autoEvent(&bench.target,msg,0);if(options.notify)notifyGame(msg);
}
static void beginCapture(Target t,I tune,I next,I live){
 if(next&&(!bench.done||bench.done>=(tune?3u:2u)||bench.tuning!=tune))return;
 if(bench.child)return;
 if(next)t=bench.target;
 H h=0;D rc=acquire(&t,tune,&h);
 if(rc){failed(L"Cannot verify the game process",rc);return;}
 Rule current={0};
 if(!gamePathAllowed(t.path)||captureValue(h,CPU,&current)||!current.value[CPU]){CloseHandle(h);warn(window,L"Select an accessible running game.");return;}
 D actual=current.value[CPU],phase=next?bench.done:0;
 if(tune&&(actual==1||(next&&actual!=bench.initial))){CloseHandle(h);warn(window,L"AutoTune requires a stable, non-Real Time baseline. Restart the test.");return;}
 D target=actual;
 if(tune&&phase)target=phase==1?(actual==3?4:3):(actual==2?4:2);
 W question[1500];fmt(question,L"%ls (PID %u)\n\n%ls\n\nCPU priority   %ls\n\nReturn to the same game scene within 5 seconds. Capture for 30 seconds with PresentMon?",t.path,t.pid,tune?L"AutoTune compares the current priority with two alternatives. Each trial is temporary. High priority may affect other apps.":L"Benchmark only. No settings will be changed.",labels[CPU][target-1]);
 if(live)fmt(question,L"Show live FPS and detect slow frames for %ls (PID %u) for up to 10 minutes? Uses PresentMon. Starting a new session clears the previous comparison. Stop with Tools > Cancel capture.",t.path,t.pid);
 if(!ask(window,question)||!ensureMonitor()){CloseHandle(h);return;}
 if(!next){zero(bench);bench.target=t;bench.initial=actual;bench.tuning=tune;bench.live=live;}
 bench.phase=phase;bench.priority[phase]=target;bench.handle=h;
 bench.seen=bench.cancel=0;zero(bench.data);bench.data.pid=t.pid;bench.lastData=0;
 Inherit sa={sizeof sa,0,1};H out=0;
 if(!CreatePipe(&bench.pipe,&out,&sa,1048576)||!SetHandleInformation(bench.pipe,1,0)||!SetTimer(window,11,150,0)){
  if(out)CloseHandle(out);
  releaseCapture();warn(window,L"Cannot initialize capture.");return;
 }
 if(tune&&phase){
  if(captureValue(h,CPU,&current)||current.value[CPU]!=actual){CloseHandle(out);releaseCapture();warn(window,L"CPU priority changed. Retry.");return;}
  bench.trial=target;current.value[CPU]=target;rc=applySetting(h,CPU,&current);
  if(rc){restoreCapture();CloseHandle(out);releaseCapture();failed(L"Trial priority not verified",rc);return;}
 }
 W command[1600],sys[260];StartInfo si={0};si.size=sizeof si;si.flags=256;si.output=si.error=out;
 struct {H process,thread;D pid,tid;} pi={0};
 bench.start=GetTickCount64();
 fmt(command,L"\"%ls\" --process_id %u --output_stdout --v1_metrics --no_console_stats --no_track_input --delay %u --timed %u --terminate_after_timed --terminate_on_proc_exit --session_name Pulse%u_%llu",presentMon,t.pid,live?0u:5u,live?600u:30u,myPid,bench.start);
 D len=GetSystemDirectoryW(sys,COUNT(sys));
 si.input=CreateFileW(L"NUL",0x80000000,3,&sa,3,0x80,0);
 I ok=si.input!=BAD&&len&&len<COUNT(sys)&&CreateProcessW(presentMon,command,0,0,1,0x08000000,0,sys,&si,&pi);
 D launchError=ok?0:last();
 if(si.input!=BAD)CloseHandle(si.input);
 CloseHandle(out);
 if(!ok){restoreCapture();releaseCapture();failed(L"Cannot launch bundled PresentMon. Check Windows application permissions.",launchError);return;}
 CloseHandle(pi.thread);bench.child=pi.process;record(live?L"Live FPS capture started. Use Tools to cancel.":L"PresentMon starting. Return to the game. Results will be available in Tools.",0);
}
