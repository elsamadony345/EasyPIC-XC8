#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* Connect RD4 (SDO) to RD3 (SDI). RB1 lights on a successful loopback. */
void main(void) {
    Soft_SPI_Init(); TRISB1_bit = 0;
    RB1_bit = Soft_SPI_Read(0xa5) == 0xa5;
    while (1) { }
}
