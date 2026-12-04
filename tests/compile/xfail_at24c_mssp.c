/* EXPECT-ERROR: ep_conflict_mssp */
#define _XTAL_FREQ 20000000UL

#include "EasyPIC.h"
void main(void) { AT24C_Init(); SPI1_Init(); }
