#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned char pressed;
void main(void) {
    pressed = Button(&PORTB, 0, 0, 0);
    pressed = Button(&PORTC, 7, 255, 1);
    while (1) { }
}
