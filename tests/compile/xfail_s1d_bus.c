/* EXPECT-ERROR: choose an eight-bit data port */
#define _XTAL_FREQ 20000000UL
#define S1D13700_DATA PORTA
#include "EasyPIC.h"
void main(void) {}
