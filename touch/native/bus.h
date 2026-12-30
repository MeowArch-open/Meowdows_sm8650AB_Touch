// GPIO SPI mode 0 for zorn. Caller provides ZT_GET, ZT_SET, ZT_US and ZornCrc.
// GPIO48 MISO, 49 MOSI, 50 CLK, 51 CS. IO bit 1 sets the output level.
static inline void ZtTransfer(DEVICE *d,unsigned char *buf, unsigned len) {
    ZT_SET(51,0);
    for(unsigned i=0;i<len;i++) {
        unsigned b=buf[i],rx=0;
        for(unsigned mask=128;mask;mask>>=1) {
            ZT_SET(49,(b&mask)?2:0);
            ZT_US(1);
            ZT_SET(50,2);
            ZT_US(1);
            rx=(rx<<1)|(ZT_GET(48)&1);
            ZT_SET(50,0);
        }
        buf[i]=(unsigned char)rx;
    }
    ZT_SET(51,2);
    ZT_SET(49,0);
    ZT_US(160);
}
static inline unsigned ZtReadByte(DEVICE *d,unsigned char reg,unsigned *trace) {
    for(unsigned n=0;n<3;n++){
        unsigned char b[10]={reg,0xa0,0,1};
        ZtTransfer(d,b,10);
        unsigned crc=b[8]|(unsigned)b[9]<<8;
        *trace=((unsigned)b[3]<<24)|((unsigned)b[7]<<16)|crc;
        if(!(b[3]&0xa0) && ZornCrc(b+7,1)==crc)return b[7];
        ZT_US(500);
    }
    return 256;
}
// Only a CRC-verified FT3683 may enter TIC mode. Store traces for both ID reads.
static inline unsigned ZtIdentify(DEVICE *d,unsigned trace[3]) {
    unsigned hi=ZtReadByte(d,0xa3,&trace[0]);
    unsigned lo=ZtReadByte(d,0x9f,&trace[1]);
    if(hi!=0x36 || lo!=0x83)return 1;
    for(unsigned n=0;n<3;n++) {
        unsigned char mode[8]={0x9e,0,0,1,0,0,0,0};
        ZtTransfer(d,mode,8);
        ZT_US(1000);
        if(!(mode[3]&0xa0) && ZtReadByte(d,0x9e,&trace[2])==0)return 0;
    }
    return 2;
}
