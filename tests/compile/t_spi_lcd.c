#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    SPI1_Init();
    SPI_Lcd_Config(0);
    SPI_Lcd_Out(2, 3, "PIC");
    SPI_Lcd_Cmd(_LCD_CLEAR); SPI_Lcd_Chr(1,1,0);
    SPI_Lcd_Chr_Cp(1); SPI_Lcd_Out_Cp("X");
    while (1) { }
}
