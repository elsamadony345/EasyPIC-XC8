#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

/* RB0 lights when the target is within 250 mm. RC6 prints distance in mm. */
void main(void) {
    unsigned int mm;
    char value[6];
    Sonar_Init();
    UART1_Init(9600);
    TRISB0_bit = 0;
    while (1) {
        mm = Sonar_ReadMM(0);
        RB0_bit = mm <= 250u;
        if (mm == SONAR_NONE) UART1_Write_Text("none");
        else { WordToStr(mm, value); UART1_Write_Text(value); }
        UART1_Write(13); UART1_Write(10);
        Delay_ms(60);
    }
}
