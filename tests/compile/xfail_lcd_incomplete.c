/* EXPECT-ERROR: EasyPIC LCD: */
#define _XTAL_FREQ 20000000UL
#define LCD_D7 RD7_bit
#include "EasyPIC.h"
void main(void) {
    Lcd_Init();
    while (1) { }
}
