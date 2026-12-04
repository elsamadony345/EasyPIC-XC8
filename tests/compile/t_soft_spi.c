#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned char reply;
void main(void) {
    I2C1_Init(100000);
    Soft_SPI_Init(); Soft_SPI_Write(0x35);
    reply = Soft_SPI_Read(0xa5);
    while (1) { }
}
