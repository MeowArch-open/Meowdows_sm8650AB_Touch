#pragma once
#include "fts.h"
/* The panel reports portrait coordinates. Windows applies display rotation.
   Released and live IDs are disjoint, so one scan fits all ten IDs. */
typedef struct { unsigned active; ZornContact last[10]; } TouchState;
typedef struct { unsigned char tip,id; unsigned short x,y; } Finger;
typedef struct { unsigned count; Finger fingers[10]; } Scan;
static inline void AppendFinger(Scan *s,ZornContact c,unsigned down){
    Finger *p=&s->fingers[s->count++];
    p->id=(unsigned char)c.id;p->tip=(unsigned char)down;
    p->x=(unsigned short)c.x;p->y=(unsigned short)c.y;
}
static inline int DecodeScans(TouchState *state,const unsigned char *rx,unsigned length,Scan scans[1]){
    ZornContact points[10];
    int n=ZornContacts(rx,length,points);
    if(n<0)return n;
    unsigned live=0;
    for(int i=0;i<n;i++)live|=1u<<points[i].id;
    unsigned released=state->active&~live;
    scans[0].count=0;
    for(unsigned id=0;id<10;id++)if(released&(1u<<id))AppendFinger(scans,state->last[id],0);
    for(int i=0;i<n;i++){
        ZornContact p=points[i];
        AppendFinger(scans,p,1);
        state->last[p.id]=p;
    }
    state->active=live;
    return scans[0].count?1:0;
}
static inline unsigned TouchRead(unsigned char *tx,unsigned capacity,unsigned reg){
    if(reg!=0x01&&reg!=0xa3&&reg!=0x9f&&reg!=0x9e)return 0;
    unsigned len=reg==1?84:1;
    if(!tx||capacity<len+9)return 0;
    for(unsigned i=0;i<len+9;i++)tx[i]=0;
    tx[0]=(unsigned char)reg;tx[1]=0xa0;tx[3]=(unsigned char)len;
    return len+9;
}
