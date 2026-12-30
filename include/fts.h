/* Zorn SPI mode 0. Caller keeps CS high >=150 us between transfers.
 * Based on local testa/linux/drivers/input/touchscreen/focaltech-spi-ts.c.
 * Only valid after controller enters TIC mode. No hardware access here. */
#ifndef ZORN_FTS_H
#define ZORN_FTS_H
typedef struct { unsigned id, x, y; } ZornContact;
static inline unsigned ZornCrc(const unsigned char *p, unsigned n) {
    unsigned crc = 65535;
    while (n--) {
        crc ^= *p++;
        for (unsigned j=0;j<8;j++) crc = (crc>>1) ^ ((crc&1)?0x8408:0);
    }
    return crc;
}
/* rx includes the seven leading status/dummy bytes and trailing CRC.
 * Returns active count, negative on invalid input. Ignore output on errors. */
static inline int ZornContacts(const unsigned char *rx, unsigned size, ZornContact out[10]) {
    if (!rx || !out || size!=93 || (rx[3]&0xa0)) return -1;
    if (ZornCrc(rx+7,84)!=(rx[91]|(unsigned)rx[92]<<8)) return -2;
    unsigned type=rx[8]>>4;
    if (type!=2 && type!=0) return -3;
    unsigned base=type==2?11:9, stride=type==2?8:6;
    unsigned seen=0,n=0,up=0;
    for (unsigned i=0;i<10;i++) {
        const unsigned char *p=rx+base+stride*i;
        unsigned id=p[2]>>4,flag=p[0]>>6;
        if (id>=10) break;
        if (flag==3 || (seen&(1u<<id))) return -4;
        seen|=1u<<id;
        if (flag==1) {up++; continue;}
        unsigned x=((p[0]&15)<<8)|p[1], y=((p[2]&15)<<8)|p[3];
        if(x>=1440 || y>=3200) return -5;
        out[n].id=id; out[n].x=x; out[n].y=y; n++;
    }
    // Some reports count explicit UP records in TD_STATUS.
    unsigned count=rx[8]&15;
    return (n==count || (up && n+up==count))?(int)n:-6;
}
#endif
