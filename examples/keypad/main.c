#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* RD0..3 rows, RD4..7 columns with 10 kOhm pull-ups. Binary key code on RB0..4. */
void main(void) {
    Keypad_Init();
    TRISB = 0xe0;
    while (1) PORTB = Keypad_Key_Press();
}
