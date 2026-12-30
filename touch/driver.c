#include <ntddk.h>
#define WDF_TYPE_DEFAULT_SECTION_NAME ".rdata"
#include <wdf.h>
#include "packet.h"
#include "reports.h"
DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_UNLOAD Unload;
EVT_WDF_IO_QUEUE_IO_DEVICE_CONTROL Control;
static WDFDEVICE device;
static PULONG lines[6];
static const ULONG pins[]={48,49,50,51,161,162};
static const ULONG expected[]={0x80,0x280,0x280,0x3c3,0x2c3,0xc3};
#define ZT_SET(n,v) WRITE_REGISTER_ULONG(lines[(n)-48]+1,(v))
#define ZT_GET(n) READ_REGISTER_ULONG(lines[(n)-48]+1)
#define ZT_US(u) KeStallExecutionProcessor(u)
#include "bus.h"
static BOOLEAN match(void){
 for(unsigned i=0;i<6;i++)
  if((READ_REGISTER_ULONG(lines[i])&1023)!=expected[i])return FALSE;
 return TRUE;
}
static BOOLEAN initialized;
void Control(WDFQUEUE q,WDFREQUEST r,size_t out,size_t in,ULONG code){
 UNREFERENCED_PARAMETER(q);
 TouchPacket *p;
 NTSTATUS st=STATUS_INVALID_PARAMETER;
 if(code!=ZT_CONTROL || in!=0 || out!=sizeof(*p))goto end;
 st=WdfRequestRetrieveOutputBuffer(r,sizeof(*p),(PVOID*)&p,NULL);
 if(!NT_SUCCESS(st))goto end;
 RtlZeroMemory(p,sizeof(*p));
 if(!match()){
  initialized=FALSE;
  p->stage=3;
  for(unsigned i=0;i<6;i++)p->trace[i/2]|=(READ_REGISTER_ULONG(lines[i])&65535)<<((i%2)*16);
  goto end;
 }
 p->irq=READ_REGISTER_ULONG(lines[5]+1)&1;
 if(!initialized){
  p->stage=ZtIdentify(p->trace);
  if(!p->stage){initialized=TRUE;p->stage=4;}
  goto end;
 }
 TouchRead(p->frame,sizeof(p->frame),1);
 ZtTransfer(p->frame,sizeof(p->frame));
end:
 WdfRequestCompleteWithInformation(r,st,NT_SUCCESS(st)?sizeof(*p):0);
}
static void cleanup(void){
 if(device){WdfObjectDelete(device);device=NULL;}
 for(unsigned i=0;i<6;i++)if(lines[i]){MmUnmapIoSpace(lines[i],4096);lines[i]=NULL;}
}
void Unload(WDFDRIVER driver){
 UNREFERENCED_PARAMETER(driver);
 cleanup();
}
NTSTATUS DriverEntry(PDRIVER_OBJECT drv,PUNICODE_STRING path){
 WDF_DRIVER_CONFIG cfg;
 WDFDRIVER driver;
 WDF_IO_QUEUE_CONFIG io;
 WDF_OBJECT_ATTRIBUTES attr;
 DECLARE_CONST_UNICODE_STRING(sec,L"D:P(A;;GA;;;SY)(A;;GA;;;BA)");
 DECLARE_CONST_UNICODE_STRING(name,L"\\Device\\ZornTouch41");
 DECLARE_CONST_UNICODE_STRING(link,L"\\DosDevices\\Global\\ZornTouch41");
 WDF_DRIVER_CONFIG_INIT(&cfg,WDF_NO_EVENT_CALLBACK);
 cfg.DriverInitFlags=WdfDriverInitNonPnpDriver;
 cfg.EvtDriverUnload=Unload;
 WDF_OBJECT_ATTRIBUTES_INIT(&attr);
 attr.ExecutionLevel=WdfExecutionLevelPassive;
 NTSTATUS st=WdfDriverCreate(drv,path,&attr,&cfg,&driver);
 if(!NT_SUCCESS(st))return st;
 PWDFDEVICE_INIT init=WdfControlDeviceInitAllocate(driver,&sec);
 if(!init)return STATUS_INSUFFICIENT_RESOURCES;
 WdfDeviceInitSetCharacteristics(init,FILE_DEVICE_SECURE_OPEN,FALSE);
 WdfDeviceInitSetExclusive(init,TRUE);
 st=WdfDeviceInitAssignName(init,&name);
 if(NT_SUCCESS(st))st=WdfDeviceCreate(&init,WDF_NO_OBJECT_ATTRIBUTES,&device);
 if(init)WdfDeviceInitFree(init);
 if(!NT_SUCCESS(st))return st;
 PHYSICAL_ADDRESS base;
 for(unsigned i=0;i<6;i++){
  base.QuadPart=0xf100000ull+4096ull*pins[i];
  lines[i]=MmMapIoSpaceEx(base,4096,PAGE_READWRITE|PAGE_NOCACHE);
  if(!lines[i]){st=STATUS_INSUFFICIENT_RESOURCES;goto fail;}
 }
 WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&io,WdfIoQueueDispatchSequential);
 io.PowerManaged=WdfFalse; io.EvtIoDeviceControl=Control;
 st=WdfIoQueueCreate(device,&io,WDF_NO_OBJECT_ATTRIBUTES,NULL);
 if(NT_SUCCESS(st))st=WdfDeviceCreateSymbolicLink(device,&link);
 if(!NT_SUCCESS(st))goto fail;
 WdfControlFinishInitializing(device);
 return STATUS_SUCCESS;
fail:
 cleanup();return st;
}
