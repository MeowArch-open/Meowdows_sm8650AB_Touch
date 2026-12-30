// Zorn's RpmhDxe rev 1.1, DRV 2. Non-explicit handle, active set, completion.
typedef EFI_STATUS (EFIAPI *ZT_CREATE)(UINT32,CONST CHAR8 *,VOID **);
typedef EFI_STATUS (EFIAPI *ZT_ISSUE)(VOID *,UINT32,BOOLEAN,UINT32,UINT32,UINT32 *);
typedef EFI_STATUS (EFIAPI *ZT_CHURN)(VOID *,UINT32);
#define ZT_PIN(N) ((volatile UINT32 *)(UINTN)(0x0f100000U+0x1000U*(N)))
#define ZT_SET(N,V) (ZT_PIN(N)[1]=(V))
#define ZT_GET(N) (ZT_PIN(N)[1])
#define ZT_US(N) gBS->Stall(N)
// INSERT_BUS
STATIC VOID ZtStart(UINT64 *R,UINT32 Av,UINT32 Io) {
  CONST UINT32 Pins[]={48,49,50,51,161,162};
  CONST UINT32 Address[]={Av,Av+4,Io,Io+4};
  CONST UINT32 Value[]={3200,1,1800,1};
  VOID *Handle=NULL;
  UINT32 Trace[3]={0};
  EFI_STATUS Rc;
  if (Av!=0x41700 || Io!=0x40900 || !R[6] || !R[11] || !R[19]) return;
  for (UINTN K=0;K<ARRAY_SIZE(Pins);K++) {
    UINT32 Cfg=ZT_PIN(Pins[K])[0];
    if (Cfg!=1) {
      DEBUG ((DEBUG_ERROR,"[ZT41] gpio%u unexpected cfg=%x\n",Pins[K],Cfg));
      return;
    }
  }
  DrawLine(12,"ZT41 RPMh",COLOR_HEADER);
  Rc=((ZT_CREATE)(UINTN)R[6])(2,"zorn-touch",&Handle);
  DEBUG ((DEBUG_ERROR,"[ZT41] handle=%r\n",Rc));
  if (EFI_ERROR(Rc) || !Handle) return;
  ZT_SET(161,0);
  ZT_PIN(161)[0]=0x2c0; // output low, 8mA
  for (UINTN K=0;K<ARRAY_SIZE(Address);K++) {
    UINT32 Req=0;
    Rc=((ZT_ISSUE)(UINTN)R[19])(Handle,0,TRUE,Address[K],Value[K],&Req);
    if (!EFI_ERROR(Rc) && Req) Rc=((ZT_CHURN)(UINTN)R[11])(Handle,Req);
    DEBUG ((DEBUG_ERROR,"[ZT41] vote %x=%u req=%u rc=%r\n",Address[K],Value[K],Req,Rc));
    if (EFI_ERROR(Rc)) {
      ZT_PIN(161)[0]=1;
      return;
    }
    ZT_US(2000);
  }
  DrawLine(12,"ZT41 FT3683 SPI",COLOR_HEADER);
  ZT_SET(51,2);
  ZT_PIN(51)[0]=0x3c3; // CS high, pull up, 16mA
  ZT_SET(49,0);
  ZT_SET(50,0);
  ZT_PIN(49)[0]=0x280;
  ZT_PIN(50)[0]=0x280;
  ZT_PIN(48)[0]=0x80;
  ZT_PIN(162)[0]=0xc3;
  ZT_US(2000);
  ZT_SET(161,2);
  ZT_PIN(161)[0]=0x2c3;
  ZT_US(220000);
  UINT32 Step=ZtIdentify(Trace);
  DEBUG ((DEBUG_ERROR,"[ZT41] fts step=%u a3=%08x 9f=%08x tic=%08x rst=%x irq=%x cs=%x\n",
          Step,Trace[0],Trace[1],Trace[2],ZT_GET(161),ZT_GET(162),ZT_GET(51)));
  if (Step==0) {
    UINT8 Frame[93]={1,0xa0,0,84};
    ZornContact Points[10];
    ZT_US(10000);
    ZtTransfer(Frame,93);
    DEBUG ((DEBUG_ERROR,"[ZT41] fts sample=%d status=%x hdr=%x\n",ZornContacts(Frame,93,Points),Frame[3],Frame[8]));
  }
  DrawLine(12,Step?"ZT41 check SPI log":"ZT41 FT3683 TIC OK",COLOR_HEADER);
}
#undef ZT_US
#undef ZT_SET
#undef ZT_GET
#undef ZT_PIN
