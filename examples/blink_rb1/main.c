/* Blink an LED on RB1: 200 ms on, 200 ms off.          EasyPIC-XC8 example (MIT)
 * Wiring: RB1 -> 330 ohm -> LED anode, LED cathode -> GND. 20 MHz crystal.      */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    TRISB1_bit = 0;            /* mikroC: TRISB.F1 = 0;  (same meaning) */

    while (1) {
        RB1_bit = 1;           /* mikroC: PORTB.F1 = 1; */
        Delay_ms(200);
        RB1_bit = 0;
        Delay_ms(200);
    }
}
