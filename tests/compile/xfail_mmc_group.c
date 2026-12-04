/* EXPECT-ERROR: define chip select and its direction together */
#define _XTAL_FREQ 20000000UL
#define Mmc_Chip_Select RB0_bit
#include "EasyPIC.h"
void main(void){}
