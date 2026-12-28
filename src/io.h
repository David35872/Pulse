#pragma once
#define NO_PRIV 0xc0000061u
typedef struct {D count,low,high,attributes;} SinglePrivilege;
static D setIoPriority(H h,D requested){
 D current=0;
 if(!ntGet(h,33,&current,4,0)&&current==requested)return 0;
 D rc=(D)ntSet(h,33,&requested,4);
 if(rc!=NO_PRIV)return rc;
 SinglePrivilege enable={1,0,0,2},previous={0};
 D returned=0;H token=0;
 if(!LookupPrivilegeValueW(0,L"SeIncreaseBasePriorityPrivilege",&enable.low)||
    !OpenProcessToken(GetCurrentProcess(),0x28,&token))return rc;
 SetLastError(0);
 I ok=AdjustTokenPrivileges(token,0,&enable,sizeof previous,&previous,&returned);
 D state=GetLastError();
 if(ok&&!state)rc=(D)ntSet(h,33,&requested,4);
 if(ok&&previous.count){
  SetLastError(0);
  if(!AdjustTokenPrivileges(token,0,&previous,0,0,0)||GetLastError()!=0)rc=last();
 }
 CloseHandle(token);
 return rc;
}
