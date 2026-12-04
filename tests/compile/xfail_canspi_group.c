/* EXPECT-ERROR: define CS, reset and both directions */
#define _XTAL_FREQ 20000000UL
#define CanSpi_CS RB0_bit
#include "EasyPIC.h"
void main(void){}
