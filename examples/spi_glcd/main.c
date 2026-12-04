#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    SPI1_Init();
    SPI_Glcd_Init(0);
    SPI_Glcd_Write_Text("Hi", 60, 2, 1);
    while (1) { }
}
