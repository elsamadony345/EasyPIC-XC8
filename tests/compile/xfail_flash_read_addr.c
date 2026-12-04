/* EXPECT-ERROR: flash_read_out_of_range */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { (void)FLASH_Read(0x2000u); }
