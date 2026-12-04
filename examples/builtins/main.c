#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    unsigned long value=0x12345678UL;
    TRISB0_bit=0; UART1_Init(9600); RB0_bit=1;
    VDelay_Advanced_ms(4,Clock_kHz());
    RB0_bit=0; UART1_Write(Swap(Lo(value)));
    while(1){}
}
