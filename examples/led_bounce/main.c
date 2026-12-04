/* 8-LED bounce: RB0 -> RB7 -> RB0, one step per second, endpoints not repeated.
 * Your coursework version, unchanged except the include.   EasyPIC-XC8 example (MIT) */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    TRISB = 0x00;
    PORTB = 0x01;
    while (1) {
        for (int i = 0; i < 7; i++) {      /* RB0 .. RB7 */
            Delay_ms(1000);
            PORTB <<= 1;
        }
        for (int i = 0; i < 7; i++) {      /* RB7 .. RB0 */
            Delay_ms(1000);
            PORTB >>= 1;
        }
    }
}
