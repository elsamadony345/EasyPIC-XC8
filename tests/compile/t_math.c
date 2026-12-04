/* tests/feasibility/math_check.py builds the full catalog one routine per image. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
#include <math.h>

volatile float value;
float integral_part;
volatile float result;

void main(void) {
    result = modf(value, &integral_part);
    result = sqrt(value);
    while (1) { }
}
