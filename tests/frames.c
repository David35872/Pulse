#include <assert.h>
#include "../src/win.h"
#include "../src/frames.h"
#define FEED(s) feedFrames(&f,s,sizeof(s)-1)
static Frames f;
int main(void){
 assert(readNumber("3.50001",1)==3500&&readNumber("14.12",1)==14120);
 assert(readNumber("1000",1)==1000000&&readNumber("0.001",1)==1);
 assert(readNumber("0xaB01",0)==43777&&!readNumber("0xGG",0));
 assert(!readNumber("10.2.3",1)&&!readNumber("NaN",1)&&!readNumber("-1",1));
 f.pid=1234;
 FEED("Application,ProcessID,SwapChainAddress,Runtime,SyncInterval,PresentFlags,Dropped,TimeInSeconds,msInPresentAPI,msBetween");
 FEED("Presents,AllowsTearing,PresentMode,msUntilRenderComplete,msUntilDisplayed,msBetweenDisplayChange,msFlipDelay\r\n");
 assert(f.header&&f.msCol==9);
 FEED("game.exe,1234,0x000000001234567A,DXGI,0,0,0,1.12345678901234,0.02345678901234,5.12340000000000,1,Hardware,1,2,3,4\r\n");
 assert(f.count==1&&f.frames[0]==5123&&f.chain==0x1234567A);
 zero(f);f.pid=1234;
 FEED("startup\r\nApplication,Process");FEED("ID,SwapChainAddress,MsBetweenPresents,extra\r\n");
 assert(f.header);
 FEED("another.exe,123,0xBB,5.000,0\n");assert(!f.count);
 for(D i=0;i<3000;i++){FEED("\"game, win.exe\",1234,0xB");FEED("B,10.000,0\r\n");}
 FEED("game.exe,1234,0xBA,15,0\n");assert(f.other==1);
 Scores s={0};assert(summarize(&f,&s));
 assert(s.fps==1000&&s.low==1000&&s.avg==10000&&s.p99==10000&&s.frames==3000&&!s.spikes);
 assert(f.rolling==1000);
 FEED("game.exe,1234,0xBB,60.0,0\n");
 Scores slow={0};assert(summarize(&f,&slow));
 assert(slow.spikes==1&&slow.low<900&&slow.p99==10000&&!improves(slow,s));
 assert(improves(s,slow)&&!improves(s,s));
 Scores n=s;n.fps=1029;assert(!improves(n,s));n.fps=1050;assert(improves(n,s));n.low=850;assert(!improves(n,s));
 f.other=400;assert(!summarize(&f,&s));f.other=0;
 f.total=20000000;assert(!summarize(&f,&s));
 zero(f);FEED("ProcessID,SwapChainAddress,FrameTime\n");assert(!f.header&&!summarize(&f,&s));
 for(D i=0;i<5000;i++)FEED("x");
 assert(f.invalid);
 return 0;
}
