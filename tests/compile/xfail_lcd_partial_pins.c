/* EXPECT-ERROR: EasyPIC LCD: */
/* EXPECTED FAIL: only some LCD pins defined -> friendly #error. */
#define _XTAL_FREQ 20000000UL
#define LCD_RS RD0_bit
#include "EasyPIC.h"
void main(void) { Lcd_Init(); while (1) { } }
