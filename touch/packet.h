#pragma once
#define ZT_CONTROL 0x22e004u
typedef struct {
    unsigned stage,trace[3],irq;
    unsigned char frame[93];
} TouchPacket;
