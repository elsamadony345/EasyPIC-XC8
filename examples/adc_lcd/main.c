/* Read a potentiometer on AN0 (RA0) and show it on the LCD. EasyPIC-XC8 example (MIT)
 * Wiring: 10k pot between 5V and GND, wiper -> RA0. LCD as in lcd_hello.           */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    char txt[6];
    unsigned int raw, mv;

    ADC_Init_Advanced(_ADC_AN0_ONLY);  /* AN0 analog, rest of PORTA/PORTE digital */
    Lcd_Init();
    Lcd_Cmd(_LCD_CURSOR_OFF);
    Lcd_Out(1, 1, "ADC0:");
    Lcd_Out(2, 1, "mV  :");

    while (1) {
        raw = ADC_Read(0);                                     /* 0..1023 */
        mv = (unsigned int)(((unsigned long)raw * 5000UL) / 1023UL);
        WordToStr(raw, txt); Lcd_Out(1, 7, txt);
        WordToStr(mv, txt);  Lcd_Out(2, 7, txt);
        Delay_ms(200);
    }
}
