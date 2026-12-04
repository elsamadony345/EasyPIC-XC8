/* EXPECT-ERROR: ep_conflict_mssp */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    SPI1_Write(0); (void)I2C1_Rd(0);
    while (1) { }
}
