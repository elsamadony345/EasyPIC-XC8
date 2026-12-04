/* EXPECT-ERROR: at24c_invalid_address */
#define _XTAL_FREQ 20000000UL
#define AT24C_ADDRESS 0xa0
#include "EasyPIC.h"
void main(void) { AT24C_Init(); }
