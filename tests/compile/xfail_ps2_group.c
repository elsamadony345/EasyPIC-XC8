/* EXPECT-ERROR: define both signal pins and both direction pins */
#define _XTAL_FREQ 20000000UL
#define PS2_Clock RB1_bit
#include "EasyPIC.h"
void main(void) {}
