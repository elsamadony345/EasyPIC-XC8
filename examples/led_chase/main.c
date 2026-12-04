/* 8-LED chase on PORTB: RB0, RB1, ... RB7, RB0, ... one step per second.
 * EasyPIC-XC8 example (MIT). Wiring: each RBn -> 330 ohm -> LED -> GND.        */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    unsigned char i;
    TRISB = 0x00;                          /* whole-port access works unchanged */

    while (1) {
        for (i = 0; i < 8; i++) {
            PORTB = (unsigned char)(1u << i);
            Delay_ms(1000);
        }
    }
}
