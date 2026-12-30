#pragma once
// Invert ZornRect, then downscale to the current desktop.
static inline void DesktopPoint(unsigned x,unsigned y,unsigned r,unsigned w,unsigned h,
                                long *dx,long *dy){
    unsigned a=r==0?x:r==1?3199-y:r==2?1439-x:y;
    unsigned b=r==0?y:r==1?x:r==2?3199-y:1439-x;
    *dx=(long)(a*w/((r&1)?3200:1440));
    *dy=(long)(b*h/((r&1)?1440:3200));
}

// Hold a new contact at its initial position until a deliberate movement.
// Use native panel pixels so scaling does not change the physical threshold.
typedef struct { unsigned x,y,moving; } TapAnchor;
static inline void FilterTap(TapAnchor *a,unsigned fresh,unsigned multi,unsigned *x,unsigned *y){
    if(fresh){a->x=*x;a->y=*y;a->moving=0;}
    int dx=(int)*x-(int)a->x,dy=(int)*y-(int)a->y;
    if(multi || dx*dx+dy*dy>16*16)a->moving=1;
    if(!a->moving){*x=a->x;*y=a->y;}
}
