#include <windows.h>
#include "reports.h"
#include "packet.h"
#include "map.h"
static HANDLE dev,logFile;
static TouchState state;
static POINTER_TOUCH_INFO events[10];
static POINT pos[10];
static TapAnchor anchor[10];
static DWORD w,h,rotation,flip,valid,bad,down,errors,irqLow;
static volatile LONG stopping;
static BOOL WINAPI stop(DWORD sig){
 (void)sig;
 InterlockedExchange(&stopping,1);
 return TRUE;
}
static void logline(const char *msg){
 DWORD n=lstrlenA(msg),wr;
 WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),msg,n,&wr,NULL);
 if(logFile!=INVALID_HANDLE_VALUE){
  WriteFile(logFile,msg,n,&wr,NULL);
  FlushFileBuffers(logFile);
 }
}
static void note(const char *label,DWORD a,DWORD b,DWORD c,DWORD d){
 char line[180];
 wsprintfA(line,"%s %lu %lu %lu %lu\r\n",label,a,b,c,d);
 logline(line);
}
static void status(TouchPacket *p){
 char line[150];
 wsprintfA(line,"FT3683 stage=%u trace=%08X/%08X/%08X irq=%u\r\n",
           p->stage,p->trace[0],p->trace[1],p->trace[2],p->irq);
 logline(line);
}
static int submit(Scan *scan,unsigned previous){
 unsigned count=0;
 for(unsigned id=0;id<10;id++)for(unsigned i=0;i<scan->count;i++){
  Finger f=scan->fingers[i];
  if(f.id!=id)continue;
  POINTER_TOUCH_INFO *t=&events[count++];
  POINTER_INFO *p=&t->pointerInfo;
  p->pointerType=PT_TOUCH;
  p->pointerId=id+1;
  if(f.tip){
   unsigned x=f.x,y=f.y;
   FilterTap(&anchor[id],!(previous&(1u<<id)),scan->count>1,&x,&y);
   DesktopPoint(x,y,rotation,w,h,&pos[id].x,&pos[id].y);
   p->pointerFlags=POINTER_FLAG_INRANGE|POINTER_FLAG_INCONTACT|
       ((previous&(1u<<id))?POINTER_FLAG_UPDATE:POINTER_FLAG_DOWN);
   if(!(previous&(1u<<id)))down++;
  }else p->pointerFlags=POINTER_FLAG_UP;
  p->ptPixelLocation=pos[id];
  t->touchMask=TOUCH_MASK_CONTACTAREA;
  t->rcContact=(RECT){pos[id].x-2,pos[id].y-2,pos[id].x+2,pos[id].y+2};
 }
 if(!count)return 1;
 if(InjectTouchInput(count,events))return 1;
 DWORD err=GetLastError();
 if(++errors<=4)note("InjectError count previous active",err,count,previous,state.active);
 return 0;
}
static void release(void){
 Scan s;
 s.count=0;
 for(unsigned i=0;i<10;i++)if(state.active&(1u<<i))AppendFinger(&s,state.last[i],0);
 submit(&s,state.active);
 state.active=0;
}
static void mode(void){
 DEVMODEW m;
 m.dmSize=sizeof(m);
 m.dmDriverExtra=0;
 if(!EnumDisplaySettingsW(NULL,ENUM_CURRENT_SETTINGS,&m))return;
 DWORD x=m.dmPelsWidth,y=m.dmPelsHeight,r=m.dmDisplayOrientation;
 if(!x||!y)return;
 if((r&1)!=(x>y))r=x>y?3:0;
 r=(r+flip)&3;
 if(x==w&&y==h&&r==rotation)return;
 release();
 w=x;h=y;rotation=r;
 note("Desktop W H rotation flip",w,h,rotation,flip);
}
static void stats(void){
 note("Frames valid bad downs injectErrors",valid,bad,down,errors);
}
static int run(void){
 SetProcessDPIAware();
 SetConsoleCtrlHandler(stop,TRUE);
 mode();
 if(!w||!InitializeTouchInjection(10,TOUCH_FEEDBACK_DEFAULT)){
  note("InitError",GetLastError(),0,0,0);return 1;
 }
 dev=CreateFileW(L"\\\\.\\ZornTouch41",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
 if(dev==INVALID_HANDLE_VALUE){note("OpenError",GetLastError(),0,0,0);return 1;}
 logline("Touch 41 | F8 flip 180 degrees | F12 stop | keep this window open\r\n");
 DWORD last=GetTickCount(),check=last,good=last;
 unsigned attempts=0,pressed=0;
 int rc=0;
 while(!stopping && !(GetAsyncKeyState(VK_F12)&0x8000)){
  TouchPacket packet;
  DWORD bytes=0,now=GetTickCount();
  unsigned key=GetAsyncKeyState(VK_F8)&0x8000;
  if(key&&!pressed){flip^=2;mode();}
  pressed=key;
  if(now-check>=500){mode();check=now;}
  if(!DeviceIoControl(dev,ZT_CONTROL,NULL,0,&packet,sizeof(packet),&bytes,NULL)||bytes!=sizeof(packet)){
   note("ControlError bytes",GetLastError(),bytes,0,0);rc=1;break;
  }
  if(packet.stage){
   status(&packet);
   if(packet.stage==4){logline("FT3683 TIC ready. Try tapping and dragging.\r\n");Sleep(25);continue;}
   if(packet.stage==3||++attempts>=3){rc=1;break;}
   Sleep(250);continue;
  }
  irqLow+=!packet.irq;
  Scan s;
  TouchState next=state;
  int result=DecodeScans(&next,packet.frame,93,&s);
  if(result<0){
   if(++bad<=4)note("BadFrame reason status hdr irq",-result,packet.frame[3],packet.frame[8],packet.irq);
   if(now-good>=180&&state.active)release();
  }else{
   good=now;valid++;
   if(!result||submit(&s,state.active))state=next;
   else release();
  }
  if(now-last>=5000){stats();last=now;}
  Sleep(6);
 }
 release();
 stats();note("IRQ low samples",irqLow,0,0,0);
 CloseHandle(dev);
 return rc;
}
void start(void){
 logFile=CreateFileW(L"touch.log",FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 logline("\r\nZorn touch 41.1\r\n");
 int rc=run();
 if(logFile!=INVALID_HANDLE_VALUE)CloseHandle(logFile);
 ExitProcess(rc);
}
