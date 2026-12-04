/* Compile test: the main example in docs/getting-started.md, verbatim (keep in sync). */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    char txt[7];
    unsigned int pot;

    Lcd_Init();                       /* LCD on RB0-RB5 (mikroC EasyPIC wiring) */
    Lcd_Cmd(_LCD_CURSOR_OFF);
    UART1_Init(9600);                 /* RC6 TX, RC7 RX */
    Motor_Init();                     /* L298N: EN=RC2 (PWM), IN1=RD0, IN2=RD1 */

    while (1) {
        pot = ADC_Read(0);                            /* 0..1023 on RA0 */
        Motor1_Forward((unsigned char)(pot / 11));    /* ~0..93 % */
        IntToStr((int)pot, txt);
        Lcd_Out(1, 1, "Pot:");
        Lcd_Out(1, 6, txt);
        UART1_Write_Text(txt); UART1_Write_Text("\r\n");
        Delay_ms(100);
    }
}
