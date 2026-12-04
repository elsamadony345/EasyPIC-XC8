#define _XTAL_FREQ 20000000UL
#define EASYPIC_FLASH_FIRST_WORD 0x1ff8u
#define EASYPIC_FLASH_END_WORD 0x2000u
#include "EasyPIC.h"
/* The final eight program words are reserved. RB1 lights on successful readback. */
void main(void) {
    static const uint16_t pattern[4] = {0x1357, 0x2468, 0x003f, 0x3102};
    unsigned char i = 0;
    TRISB1_bit = 0;
    while (i < 4u && FLASH_Read(0x1ff8u + i) == pattern[i]) ++i;
    if (i != 4u) FLASH_Write(0x1ff8u, pattern);
    for (i = 0; i < 4u && FLASH_Read(0x1ff8u + i) == pattern[i]; ++i) { }
    RB1_bit = i == 4u;
    while (1) { }
}
