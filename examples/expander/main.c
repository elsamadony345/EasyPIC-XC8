#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* MCP23S17 at address 0. GPA0 drives an LED through 1 kOhm to ground. */
void main(void) {
    SPI1_Init(); Expander_Init(0);
    Expander_Set_DirectionPortA(0,0xfe);
    Expander_Write_PortA(0,1);
    while (1) { }
}
