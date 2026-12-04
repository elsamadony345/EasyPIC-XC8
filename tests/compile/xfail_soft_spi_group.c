/* EXPECT-ERROR: define CLK, SDI, SDO and all three direction pins */
#define _XTAL_FREQ 20000000UL
#define SoftSpi_SDI RB6_bit
#include "EasyPIC.h"
void main(void) {}
