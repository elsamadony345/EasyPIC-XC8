/* EXPECT-ERROR: reserve aligned four-word blocks */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_FLASH_FIRST_WORD 4
#define EASYPIC_FLASH_END_WORD 0x101
#include "EasyPIC.h"
void main(void) {}
