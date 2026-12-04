#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
static unsigned char invert(unsigned char b) { return (unsigned char)~b; }
static void serial(unsigned char b) { UART1_Write(b); }
void main(void) {
    SPI1_Init(); UART1_Init(9600);
    SPI_Set_Active(SPI1_Read,SPI1_Write);
    SPI_Write(0xa5);
    SPI_Set_Active(invert,serial);
    SPI_Write(SPI_Read(0x5a));
    while (1) { }
}
