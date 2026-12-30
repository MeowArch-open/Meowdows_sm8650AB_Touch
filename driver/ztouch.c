#include <ntddk.h>
#define WDF_TYPE_DEFAULT_SECTION_NAME ".rdata"
#include <wdf.h>
#include <vhf.h>
#include "../include/reports.h"
#include "../include/map.h"
// Parallel report: ten tip/id/X/Y records, scan time in 100us, record count.
#define CONTACT 0x05,13,0x09,0x22,0xa1,2,0x09,0x42,0x15,0,0x25,1,0x75,1,0x95,1,0x81,2, \
 0x75,7,0x81,3,0x09,0x51,0x25,9,0x75,8,0x81,2,0x05,1,0x09,0x30,0x75,16, \
 0x26,0x9f,5,0x55,0x0e,0x65,0x11,0x35,0,0x46,0xa8,2,0x81,2, \
 0x09,0x31,0x26,0x7f,12,0x46,0xf0,5,0x81,2,0x55,0,0x65,0,0x45,0,0xc0
static UCHAR descriptor[]={
 5,13,9,4,0xa1,1,0x85,1,
 CONTACT,CONTACT,CONTACT,CONTACT,CONTACT,CONTACT,CONTACT,CONTACT,CONTACT,CONTACT,
 5,13,9,0x56,0x55,12,0x66,1,0x10,0x27,255,255,0,0,0x75,16,0x81,2,
 9,0x54,0x55,0,0x65,0,0x25,10,0x75,8,0x81,2,
 0x85,2,9,0x55,0xb1,2,0xc0
};
typedef struct {
 PULONG spi,ctrl;
 VHFHANDLE vhf;
 WDFTIMER timer;
 TouchState state;
 TapAnchor anchor[10];
 unsigned bad;
 volatile LONG running;
} DEVICE;
WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(DEVICE,ctx)
#define ZT_SET(n,v) WRITE_REGISTER_ULONG(d->spi+1024*((n)-48)+1,(v))
#define ZT_GET(n) READ_REGISTER_ULONG(d->spi+1024*((n)-48)+1)
#define ZT_US(u) KeStallExecutionProcessor(u)
#include "bus.h"
DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD add;
EVT_WDF_DEVICE_PREPARE_HARDWARE prepare;
EVT_WDF_DEVICE_RELEASE_HARDWARE release;
EVT_WDF_DEVICE_D0_ENTRY enter;
EVT_WDF_DEVICE_D0_EXIT leave;
EVT_WDF_TIMER poll;
EVT_VHF_ASYNC_OPERATION feature;
void feature(PVOID a,VHFOPERATIONHANDLE op,PVOID b,PHID_XFER_PACKET p){
 (void)a;(void)b;
 NTSTATUS st=STATUS_NOT_SUPPORTED;
 if(p->reportId==2&&p->reportBufferLen>=2){
  p->reportBuffer[0]=2;p->reportBuffer[1]=10;st=STATUS_SUCCESS;
 }
 VhfAsyncOperationComplete(op,st);
}
static BOOLEAN match(DEVICE *d){
 const ULONG expected[]={0x80,0x280,0x280,0x3c3,0x2c3,0xc3};
 for(unsigned i=0;i<6;i++){
  PULONG reg=i<4?d->spi+i*1024:d->ctrl+(i-4)*1024;
  if((READ_REGISTER_ULONG(reg)&1023)!=expected[i])return FALSE;
 }
 return TRUE;
}
static void send(DEVICE *d,Scan *s,TouchState *next){
 UCHAR buf[64]={1};
 unsigned time=(unsigned)(KeQueryInterruptTime()/1000);
 buf[61]=(UCHAR)time;buf[62]=(UCHAR)(time>>8);buf[63]=(UCHAR)s->count;
 for(unsigned i=0;i<s->count;i++){
  Finger f=s->fingers[i];
  unsigned x=f.x,y=f.y;
  if(f.tip){
   FilterTap(&d->anchor[f.id],!(d->state.active&(1u<<f.id)),s->count>1,&x,&y);
   next->last[f.id].x=x;next->last[f.id].y=y;
  }
  UCHAR *p=buf+1+6*i;
  p[0]=f.tip;p[1]=f.id;p[2]=(UCHAR)x;p[3]=(UCHAR)(x>>8);p[4]=(UCHAR)y;p[5]=(UCHAR)(y>>8);
 }
 HID_XFER_PACKET packet={buf,sizeof(buf),1};
 if(NT_SUCCESS(VhfReadReportSubmit(d->vhf,&packet)))d->state=*next;
}
static void up(DEVICE *d){
 Scan s={0};TouchState next={0};
 for(unsigned i=0;i<10;i++)if(d->state.active&(1u<<i))AppendFinger(&s,d->state.last[i],0);
 if(s.count)send(d,&s,&next);
}
void poll(WDFTIMER timer){
 DEVICE *d=ctx((WDFDEVICE)WdfTimerGetParentObject(timer));
 if(!d->running)return;
 if(!match(d)){up(d);return;}
 UCHAR raw[93];Scan s;TouchState next=d->state;
 TouchRead(raw,sizeof(raw),1);
 ZtTransfer(d,raw,93);
 int rc=DecodeScans(&next,raw,93,&s);
 if(rc>=0){d->bad=0;if(rc)send(d,&s,&next);}
 else if(++d->bad>=10)up(d);
 if(d->running)WdfTimerStart(timer,WDF_REL_TIMEOUT_IN_MS(6));
}
NTSTATUS enter(WDFDEVICE dev,WDF_POWER_DEVICE_STATE old){
 (void)old;DEVICE *d=ctx(dev);unsigned trace[3]={0};
 if(!match(d)||ZtIdentify(d,trace))return STATUS_DEVICE_NOT_READY;
 d->running=1;WdfTimerStart(d->timer,WDF_REL_TIMEOUT_IN_MS(25));return STATUS_SUCCESS;
}
NTSTATUS leave(WDFDEVICE dev,WDF_POWER_DEVICE_STATE target){
 (void)target;DEVICE *d=ctx(dev);
 InterlockedExchange(&d->running,0);WdfTimerStop(d->timer,TRUE);up(d);return STATUS_SUCCESS;
}
NTSTATUS prepare(WDFDEVICE dev,WDFCMRESLIST raw,WDFCMRESLIST list){
 (void)raw;DEVICE *d=ctx(dev);
 for(ULONG i=0;i<WdfCmResourceListGetCount(list);i++){
  PCM_PARTIAL_RESOURCE_DESCRIPTOR r=WdfCmResourceListGetDescriptor(list,i);
  if(r->Type!=CmResourceTypeMemory)continue;
  PHYSICAL_ADDRESS base=r->u.Memory.Start;ULONG len=r->u.Memory.Length;
  if(base.QuadPart==0xf130000&&len==16384&&!d->spi)d->spi=MmMapIoSpaceEx(base,len,PAGE_READWRITE|PAGE_NOCACHE);
  if(base.QuadPart==0xf1a1000&&len==8192&&!d->ctrl)d->ctrl=MmMapIoSpaceEx(base,len,PAGE_READWRITE|PAGE_NOCACHE);
 }
 if(!d->spi||!d->ctrl)return STATUS_DEVICE_CONFIGURATION_ERROR;
 VHF_CONFIG c;VHF_CONFIG_INIT(&c,WdfDeviceWdmGetDeviceObject(dev),sizeof(descriptor),descriptor);
 c.VendorID=0x2808;c.ProductID=0x3683;c.VersionNumber=42;c.EvtVhfAsyncOperationGetFeature=feature;
 NTSTATUS st=VhfCreate(&c,&d->vhf);
 return NT_SUCCESS(st)?VhfStart(d->vhf):st;
}
NTSTATUS release(WDFDEVICE dev,WDFCMRESLIST list){
 (void)list;DEVICE *d=ctx(dev);
 if(d->vhf){VhfDelete(d->vhf,TRUE);d->vhf=NULL;}
 if(d->spi){MmUnmapIoSpace(d->spi,16384);d->spi=NULL;}
 if(d->ctrl){MmUnmapIoSpace(d->ctrl,8192);d->ctrl=NULL;}
 return STATUS_SUCCESS;
}
NTSTATUS add(WDFDRIVER driver,PWDFDEVICE_INIT init){
 (void)driver;
 WDF_PNPPOWER_EVENT_CALLBACKS cb;WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&cb);
 cb.EvtDevicePrepareHardware=prepare;cb.EvtDeviceReleaseHardware=release;
 cb.EvtDeviceD0Entry=enter;cb.EvtDeviceD0Exit=leave;WdfDeviceInitSetPnpPowerEventCallbacks(init,&cb);
 WDF_OBJECT_ATTRIBUTES a;WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&a,DEVICE);
 a.ExecutionLevel=WdfExecutionLevelPassive;
 WDFDEVICE dev;NTSTATUS st=WdfDeviceCreate(&init,&a,&dev);if(!NT_SUCCESS(st))return st;
 WDF_TIMER_CONFIG tc;WDF_TIMER_CONFIG_INIT(&tc,poll);tc.AutomaticSerialization=FALSE;
 WDF_OBJECT_ATTRIBUTES_INIT(&a);a.ParentObject=dev;a.ExecutionLevel=WdfExecutionLevelPassive;
 return WdfTimerCreate(&tc,&a,&ctx(dev)->timer);
}
NTSTATUS DriverEntry(PDRIVER_OBJECT driver,PUNICODE_STRING key){
 WDF_DRIVER_CONFIG cfg;WDF_DRIVER_CONFIG_INIT(&cfg,add);
 return WdfDriverCreate(driver,key,WDF_NO_OBJECT_ATTRIBUTES,&cfg,WDF_NO_HANDLE);
}
