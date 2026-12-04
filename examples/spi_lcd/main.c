#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    SPI1_Init();
    SPI_Lcd_Config(0);
    SPI_Lcd_Out(2, 3, "PIC");
    while (1) { }
}
