/* EXPECT-ERROR: define CS, RST and both direction pins */
#define _XTAL_FREQ 20000000UL
#define SPExpanderCS RB2_bit
#include "EasyPIC.h"
void main(void) {}
