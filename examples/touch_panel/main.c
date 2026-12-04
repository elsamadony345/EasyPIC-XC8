#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    unsigned int x, y;
    TP_Init(128,64,0,1);
    TP_Set_ADC_Threshold(900);
    UART1_Init(9600);
    for (;;) {
        if (!TP_Get_Coordinates(&x,&y)) {
            UART1_Write((unsigned char)x); UART1_Write((unsigned char)y);
        }
        Delay_ms(25);
    }
}
