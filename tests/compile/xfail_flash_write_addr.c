/* EXPECT-ERROR: flash_write_outside_aligned_application_region */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_FLASH_FIRST_WORD 0x1ff8u
#define EASYPIC_FLASH_END_WORD 0x2000u
#include "EasyPIC.h"
void main(void) { uint16_t data[4]; FLASH_Write(0x1ff9u,data); }
