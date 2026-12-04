/* Same blink, written with EXACT mikroC dot syntax.     EasyPIC-XC8 example (MIT)
 * EASYPIC_DOT_SYNTAX turns PORTB/TRISB/... into bit-addressable registers.
 * In this mode a whole byte is written as PORTB.value = 0xFF (not PORTB = 0xFF). */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_DOT_SYNTAX
#include "EasyPIC.h"

void main(void) {
    TRISB.F1 = 0;
    PORTB.value = 0x00;

    while (1) {
        PORTB.F1 = 1;
        Delay_ms(200);
        PORTB.F1 = 0;
        Delay_ms(200);
    }
}
