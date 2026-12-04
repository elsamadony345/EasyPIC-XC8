#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned char sink;
void main(void) {
    I2C1_Init(100000); I2C1_Init(400000);
    sink = I2C1_Start(); sink = I2C1_Wr(0xA0); I2C1_Repeated_Start(); sink = I2C1_Rd(0);
    sink = I2C1_Is_Idle(); sink = I2C1_Error(); I2C1_Stop();
    while (1) { }
}
