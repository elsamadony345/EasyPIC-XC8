/* EXPECT-ERROR: ep_conflict_mssp */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
static void setup(void) { SPI1_Init(); }
void main(void) {
    setup(); I2C1_Init(100000);
    while (1) { }
}
