/* EXPECT-ERROR: define the direction-control pin and its TRIS together */
#define _XTAL_FREQ 20000000UL
#define RS485_rxtx_pin RB4_bit
#include "EasyPIC.h"
void main(void) {}
