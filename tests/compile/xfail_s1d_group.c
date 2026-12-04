/* EXPECT-ERROR: define WR, RD, A0, RES, CS and their directions */
#define _XTAL_FREQ 20000000UL
#define S1D13700_RES RB2_bit
#include "EasyPIC.h"
void main(void) {}
