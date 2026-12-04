#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    MM_Init();
    unsigned char *p=Malloc(8);
    unsigned char *q=Malloc(6);
    TRISB0_bit=0; RB0_bit=0;
    if (p && q) {
        p[7]=0x5a; q[0]=0xa5;
        if (p[7]==0x5a && q[0]==0xa5) {
            FreeMem(p,8); FreeMem(q,6);
            RB0_bit=(MM_TotalFreeMemSize()==HEAP_SIZE-1 && MM_LargestFreeMemBlock()==HEAP_SIZE-1);
        }
    }
    while (1) { }
}
