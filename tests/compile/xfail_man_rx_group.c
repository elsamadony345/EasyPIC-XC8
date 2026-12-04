/* EXPECT-ERROR: define MANRXPIN and MANRXPIN_Direction together */
#define _XTAL_FREQ 20000000UL
#define MANRXPIN RB0_bit
#include "EasyPIC.h"
void main(void) {}
