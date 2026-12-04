#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned char reply;
void main(void) {
    SPI1_Init();
    Soft_I2C_Init(); Soft_I2C_Start();
    reply = Soft_I2C_Write(0xa0); Soft_I2C_Start();
    reply = Soft_I2C_Read(1); reply = Soft_I2C_Read(0);
    Soft_I2C_Stop(); Soft_I2C_Break();
    while (1) { }
}
