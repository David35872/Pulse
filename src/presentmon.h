#pragma once
#define PM_BIN L"PresentMon-2.6.1-x64.exe"
#define PM_SIZE 980320u
static const B pmDigest[32]={
 0x80,0x9c,0x33,0x96,0x27,0x13,0x6c,0xb6,0x18,0xb1,0xc7,0x02,0xa3,0x30,0x04,0x56,
 0x14,0xd9,0x0b,0xed,0x42,0xa9,0xa4,0xc7,0x4f,0x0d,0x81,0x7d,0x81,0x42,0x84,0x5a
};
static const Str pmFiles[]={PM_BIN,L"LICENSE.txt",L"THIRD_PARTY.txt"};
static W presentMon[PATHLEN],pmDirectory[PATHLEN];
static H monitorLock,pmDirectoryLock,pmBaseLock;
static D pmWritten;
static I pmValid(B*bytes,D size){
 if(!bytes||size!=PM_SIZE)return 0;
 H alg=0;B hash[32];
 if(BCryptOpenAlgorithmProvider(&alg,L"SHA256",0,0))return 0;
 I rc=BCryptHash(alg,0,0,bytes,size,hash,sizeof hash);
 BCryptCloseAlgorithmProvider(alg,0);
 return !rc&&!memcmp(hash,pmDigest,sizeof hash);
}
static I pmMatches(H file,const B*data,D size){
 D high=0;
 if(GetFileSize(file,&high)!=size||high)return 0;
 B buf[8192];
 for(D i=0;i<size;){
  D got=0,n=size-i;if(n>sizeof buf)n=sizeof buf;
  if(!ReadFile(file,buf,n,&got,0)||got!=n||memcmp(buf,data+i,n))return 0;
  i+=n;
 }
 return 1;
}
static H pmPinDirectory(Str dir){
 H h=CreateFileW(dir,128,3,0,3,0x02200000,0);
 if(h==BAD)return 0;
 if((GetFileAttributesW(dir)&0x410)!=16){CloseHandle(h);SetLastError(5);return 0;}
 return h;
}
static void forgetMonitor(void){
 if(monitorLock)CloseHandle(monitorLock);
 monitorLock=0;presentMon[0]=0;
 if(pmDirectoryLock){
  while(pmWritten){
   W file[PATHLEN];fmt(file,L"%ls\\%ls",pmDirectory,pmFiles[--pmWritten]);
   DeleteFileW(file);
  }
  CloseHandle(pmDirectoryLock);pmDirectoryLock=0;
  RemoveDirectoryW(pmDirectory);
 }
 if(pmBaseLock)CloseHandle(pmBaseLock);
 pmBaseLock=0;pmDirectory[0]=0;
}
static D prepareMonitor(void){
 if(monitorLock)return 0;
 B*data[3];D sizes[3];
 for(D i=0;i<COUNT(pmFiles);i++){
  H res=FindResourceW(0,RES(102+i),RES(10));
  if(!res||!(sizes[i]=SizeofResource(0,res)))return 1812;
  H loaded=LoadResource(0,res);
  if(!loaded||!(data[i]=LockResource(loaded)))return 1812;
 }
 if(!pmValid(data[0],sizes[0]))return 577;
 if(lstrlenW(folder)>190)return 206;
 pmBaseLock=pmPinDirectory(folder);if(!pmBaseLock)return last();
 U nonce;
 if(BCryptGenRandom(0,(B*)&nonce,sizeof nonce,2))return 31;
 fmt(pmDirectory,L"%ls\\PresentMon-%016llX",folder,nonce);
 Inherit sa={sizeof sa,0,0};
 if(elevated&&!ConvertStringSecurityDescriptorToSecurityDescriptorW(
    L"D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;GRGX;;;IU)",1,&sa.descriptor,0))return last();
 I created=CreateDirectoryW(pmDirectory,elevated?&sa:0);
 D err=created?0:last();
 if(sa.descriptor)LocalFree(sa.descriptor);
 if(err)return err;
 pmDirectoryLock=pmPinDirectory(pmDirectory);
 if(!pmDirectoryLock)return last();
 for(D i=0;i<COUNT(pmFiles);i++){
  W file[PATHLEN];fmt(file,L"%ls\\%ls",pmDirectory,pmFiles[i]);
  if(!writeBytes(file,data[i],sizes[i]))return last();
  pmWritten++;
  if(!i)copy(presentMon,file);
 }
 H h=CreateFileW(presentMon,0x80000000,1,0,3,0x00200000,0);
 if(h==BAD)return last();
 if((GetFileAttributesW(presentMon)&0x410)||!pmMatches(h,data[0],sizes[0])){
  CloseHandle(h);return 577;
 }
 monitorLock=h;return 0;
}
static I ensureMonitor(void){
 D code=prepareMonitor();
 if(!code)return 1;
 forgetMonitor();
 return failed(code==577?L"PresentMon integrity check failed. Reinstall Pulse":L"Cannot prepare bundled PresentMon. Check the Pulse data folder",code);
}
