#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

/* RB0 lights after password verification. RD0..7 show the low byte of the
 * number of stored templates. RB1 lights if the count was received intact. */
void main(void) {
    unsigned int count = 0;
    unsigned char status;
    TRISB = 0; PORTB = 0; TRISD = 0; PORTD = 0;
    status = fp_init();
    if (status == FP_OK) {
        RB0_bit = 1;
        status = fp_count(&count);
        if (status == FP_OK) {
            PORTD = (unsigned char)count;
            RB1_bit = 1;
        }
    }
    while (1) { }
}
