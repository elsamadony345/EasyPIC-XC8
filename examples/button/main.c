/* RB0 to GND through 10 kΩ, push-button from RB0 to +5 V. Connect an LED
 * and 330 Ω from RB1 to GND. Holding the button for 20 ms lights the LED. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    TRISB0_bit = 1;
    TRISB1_bit = 0;
    while (1) {
        RB1_bit = Button(&PORTB, 0, 20, 1) != 0u;
    }
}
