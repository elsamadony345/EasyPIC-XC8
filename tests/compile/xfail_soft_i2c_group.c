/* EXPECT-ERROR: define both pins and both direction pins */
#define _XTAL_FREQ 20000000UL
#define Soft_I2C_Scl RB0_bit
#include "EasyPIC.h"
void main(void) {}
