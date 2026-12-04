#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
const unsigned char glyph[8] = {0, 4, 14, 31, 14, 4, 0, 0};
void main(void) {
    Lcd_Init();
    Lcd_Cmd(_LCD_CLEAR);
    Lcd_Out(1, 1, "LCD");
    Lcd_Out_Cp(" ok");
    Lcd_Chr(2, 1, 'A');
    Lcd_Chr_Cp('B');
    Lcd_Custom_Char(0, glyph);
    while (1) { }
}
