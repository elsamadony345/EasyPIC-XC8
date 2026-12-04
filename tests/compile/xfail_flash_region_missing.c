/* EXPECT-ERROR: flash_write_requires_application_region */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { uint16_t data[4]; FLASH_Write(0x100,data); }
