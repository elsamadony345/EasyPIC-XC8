#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    unsigned char data[16];
    TRISB0_bit=0; TRISB1_bit=0;
    RB0_bit=0; RB1_bit=0;
    if (Mmc_Init()) { RB1_bit=1; }
    else if (!Mmc_Read_Start(0) && !Mmc_Read_Chunk(data,sizeof data) && !Mmc_Read_End()) {
        RB0_bit=1;
        UART1_Init(9600);
        for (unsigned char i=0;i<sizeof data;++i) UART1_Write(data[i]);
    } else { RB1_bit=1; }
    while (1) { }
}
