#include <assert.h>
#include <string.h>
#include "../include/fts.h"
#include "../include/map.h"
static unsigned char tx[10],rx[10];
static unsigned bits,active,clocked,mosi,mode,writes,corrupt;
static void pin(unsigned n,unsigned v){
    if(n==51){
        if(!v){assert(!active&&!clocked);active=1;bits=0;memset(tx,0,10);memset(rx,0,10);}
        else{
            assert(active&&!clocked);
            if(!tx[1]){
                assert(tx[0]==0x9e && bits==64 && tx[3]==1 && tx[7]==0);
                mode=tx[7];writes++;
            }else assert(tx[1]==0xa0 && bits==80 && tx[3]==1);
            active=0;
        }
    }else if(n==49){assert(!clocked);mosi=!!v;}
    else{
        assert(n==50 && active && clocked!=!!v);
        clocked=!!v;
        if(!clocked)return;
        tx[bits/8]=(unsigned char)((tx[bits/8]<<1)|mosi);
        if(++bits==8){
            rx[7]=tx[0]==0xa3?0x36:tx[0]==0x9f?0x83:mode;
            unsigned crc=ZornCrc(rx+7,1)^corrupt;
            rx[8]=crc;rx[9]=crc>>8;
        }
    }
}
static unsigned get(unsigned n){
    assert(n==48 && active && clocked && bits<=80);
    return rx[(bits-1)/8]>>(7-(bits-1)%8);
}
#define ZT_GET get
#define ZT_SET pin
#define ZT_US(t) ((void)(t))
#include "../firmware/bus.h"
int main(void){
    unsigned t[3]={0};
    corrupt=1;mode=0x41;
    assert(ZtIdentify(t)==1 && !writes && mode==0x41);
    corrupt=0;
    assert(ZtIdentify(t)==0 && writes==1 && !mode);
    for(unsigned r=0;r<4;r++)for(unsigned width=720;width<=1440;width+=360){
        unsigned height=width*20/9,w=r%2?height:width,h=r%2?width:height;
        for(unsigned y=0;y<h;y+=13)for(unsigned x=0;x<w;x+=11){
            unsigned a=(x*(r%2?3200:1440)+w-1)/w,b=(y*(r%2?1440:3200)+h-1)/h;
            unsigned px=r==0?a:r==1?b:r==2?1439-a:1439-b;
            unsigned py=r==0?b:r==1?3199-a:r==2?3199-b:a;
            long dx,dy;DesktopPoint(px,py,r,w,h,&dx,&dy);
            assert(dx==x&&dy==y);
        }
    }
}
