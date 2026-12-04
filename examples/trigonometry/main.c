#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* RB1 lights when the 45-degree projections both round to 707. */
static volatile unsigned int angle = 45u;
void main(void) {
    TRISB1_bit = 0;
    RB1_bit = sinE3(angle) == 707 && cosE3(angle) == 707;
    while (1) { }
}
