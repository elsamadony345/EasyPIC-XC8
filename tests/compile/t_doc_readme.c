/* Compile test: the main example in README.md, verbatim (keep in sync). */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    char txt[7];
    int n = 0;
    TRISB1_bit = 0;
    Lcd_Init();
    Lcd_Out(1, 1, "Hello EasyPIC");
    while (1) {
        RB1_bit = !RB1_bit;
        IntToStr(n++, txt);
        Lcd_Out(2, 1, txt);
        Delay_ms(500);
    }
}
