#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* RD0=SCL, RD1=SDA, each with 4.7 kOhm to VDD. RB1 high indicates NACK. */
void main(void) {
    TRISB1_bit = 0;
    Soft_I2C_Init();
    Soft_I2C_Start();
    RB1_bit = Soft_I2C_Write(0xa5) != 0;
    Soft_I2C_Stop();
    while (1) { }
}
