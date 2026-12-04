/* Push-button on RB0 toggles the LED on RB1 (debounced).   EasyPIC-XC8 example (MIT)
 * Wiring: RB0 -> button -> GND, plus 10k pull-up RB0 -> 5V (or enable weak pull-ups:
 * nRBPU = 0, done below). LED on RB1 as in blink_rb1.                              */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    TRISB0_bit = 1;                 /* input  */
    TRISB1_bit = 0;                 /* output */
    RB1_bit = 0;
    OPTION_REG_F7 = 0;              /* nRBPU = 0: PORTB weak pull-ups on */

    while (1) {
        if (Button(&PORTB, 0, 20, 0)) {         /* pressed (active low), 20 ms */
            RB1_bit = !RB1_bit;
            while (Button(&PORTB, 0, 5, 0)) { } /* wait for release */
        }
    }
}
