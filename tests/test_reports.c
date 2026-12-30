#include "../include/reports.h"
#include "../include/map.h"
#include <assert.h>
#include <string.h>
static unsigned char rx[93];
static TouchState st;
static Scan s[2];
static int frame(unsigned mask,unsigned x){
 memset(rx,0,sizeof rx);
 memset(rx+11,255,80);
 unsigned n=0;
 for(unsigned i=0;i<10;i++)if(mask&(1<<i)){
  unsigned char *p=rx+11+8*n++;
  p[0]=x>>8;p[1]=x;p[2]=i<<4;p[3]=99;
 }
 rx[8]=0x20+n;
 unsigned crc=ZornCrc(rx+7,84);rx[91]=crc;rx[92]=crc>>8;
 return DecodeScans(&st,rx,sizeof rx,s);
}
int main(void){
 assert(TouchRead(rx,92,1)==0&&TouchRead(rx,93,1)==93&&rx[3]==84);
 assert(TouchRead(rx,10,0xa3)==10&&rx[1]==0xa0&&rx[3]==1);
 assert(frame(3,0)==1&&s[0].count==2);
 assert(frame(3,1439)==1&&s[0].fingers[1].x==1439);
 rx[12]^=1;assert(DecodeScans(&st,rx,93,s)==-2&&st.active==3);
 assert(frame(2,600)==1&&!s[0].fingers[0].tip&&s[0].fingers[0].x==1439);
 assert(frame(1023,2)==1&&s[0].count==10);
 assert(frame(0,2)==1&&s[0].count==10&&!st.active);
 assert(frame(0,0)==0);
 assert(frame(1,20)==1);
 rx[11]=0x40;
 unsigned crc=ZornCrc(rx+7,84);rx[91]=crc;rx[92]=crc>>8;
 assert(DecodeScans(&st,rx,93,s)==1 && !st.active && !s->fingers[0].tip);
 assert(frame(1,21)==1 && s->fingers[0].tip);
 TapAnchor a;unsigned x=100,y=100;
 FilterTap(&a,1,0,&x,&y);
 x=110;FilterTap(&a,0,0,&x,&y);assert(x==100);
 x=117;FilterTap(&a,0,0,&x,&y);assert(x==117);
 x=103;FilterTap(&a,0,0,&x,&y);assert(x==103);
 FilterTap(&a,1,1,&x,&y);
 x=108;FilterTap(&a,0,1,&x,&y);assert(x==108);
}
