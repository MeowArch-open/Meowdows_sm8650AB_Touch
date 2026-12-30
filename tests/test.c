#include <assert.h>
#include <string.h>
#include "../include/fts.h"
int main(void) {
    unsigned char r[93]={0};
    ZornContact points[10];
    assert(ZornCrc((const unsigned char*)"123456789",9)==0x6f91);
    memset(r+19,255,72);
    r[8]=0x21; r[11]=0x85; r[12]=0x9f; r[13]=0x3c; r[14]=0x7f;
    unsigned crc=ZornCrc(r+7,84); r[91]=crc; r[92]=crc>>8;
    assert(ZornContacts(r,93,points)==1);
    assert(points[0].id==3 && points[0].x==1439 && points[0].y==3199);
    assert(ZornContacts(r,92,points)==-1);
    r[12]^=1; assert(ZornContacts(r,93,points)==-2);
    memset(r,0,sizeof r);memset(r+15,255,54);r[8]=1;r[9]=0x80;r[10]=50;r[11]=0x10;r[12]=25;
    crc=ZornCrc(r+7,84);r[91]=crc;r[92]=crc>>8;
    assert(ZornContacts(r,93,points)==1 && points[0].id==1 && points[0].x==50 && points[0].y==25);
    return 0;
}
