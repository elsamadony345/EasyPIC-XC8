/* EXPECT-ERROR: define MANTXPIN and MANTXPIN_Direction together */
#define _XTAL_FREQ 20000000UL
#define MANTXPIN RB0_bit
#include "EasyPIC.h"
void main(void) {}
