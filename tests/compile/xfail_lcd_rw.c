/* EXPECT-ERROR: LCD_RW requires */
#define _XTAL_FREQ 20000000UL
#define LCD_RW_Direction TRISB6_bit
#include "EasyPIC.h"
void main(void) {
    Lcd_Init();
    while (1) { }
}
