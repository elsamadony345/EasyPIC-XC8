/* 16x2 LCD: text on both rows and a counter.               EasyPIC-XC8 example (MIT)
 * Default wiring (mikroC EasyPIC): RS=RB4 EN=RB5 D4=RB0 D5=RB1 D6=RB2 D7=RB3,
 * RW=GND, VSS=GND, VDD=5V, VEE/V0 = 10k pot wiper (contrast).
 * To use other pins, see the commented block below.                               */
#define _XTAL_FREQ 20000000UL

/* -- LCD pins: delete these comments to rewire (all 12 lines needed) --
#define LCD_RS RD0_bit
#define LCD_EN RD1_bit
#define LCD_D4 RD4_bit
#define LCD_D5 RD5_bit
#define LCD_D6 RD6_bit
#define LCD_D7 RD7_bit
#define LCD_RS_Direction TRISD0_bit
#define LCD_EN_Direction TRISD1_bit
#define LCD_D4_Direction TRISD4_bit
#define LCD_D5_Direction TRISD5_bit
#define LCD_D6_Direction TRISD6_bit
#define LCD_D7_Direction TRISD7_bit
*/
#include "EasyPIC.h"

void main(void) {
    char txt[7];
    int count = 0;

    Lcd_Init();
    Lcd_Cmd(_LCD_CLEAR);
    Lcd_Cmd(_LCD_CURSOR_OFF);
    Lcd_Cmd(0x03);  /* Alternate HD44780 Return Home encoding, cursor at row 1. */
    Lcd_Out_Cp("Hello EasyPIC");
    Lcd_Out(2, 1, "Count:");

    while (1) {
        IntToStr(count, txt);          /* right-aligned in 6 chars */
        Lcd_Out(2, 8, txt);
        count++;
        Delay_ms(500);
    }
}
