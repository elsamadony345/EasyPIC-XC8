/* EXPECT-ERROR: define CS, RST and both directions */
#define _XTAL_FREQ 20000000UL
#define RC522_CS RB0_bit
#include "EasyPIC.h"
void main(void) {  }
