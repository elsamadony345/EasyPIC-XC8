/* RB1 LED through 1 kOhm to GND lights if the runtime square root is 3. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
#include <math.h>

static volatile float input = 9.0f;

void main(void) {
    TRISB1_bit = 0;
    RB1_bit = sqrt(input) == 3.0f;
    while (1) { }
}
