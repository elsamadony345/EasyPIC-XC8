#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    SPI1_Init();
    SPI_T6963C_Config(240,128,8,0,0,1,2,3);
    SPI_T6963C_write_text("PIC",0,0,T6963C_ROM_MODE_OR);
    while (1) { }
}
