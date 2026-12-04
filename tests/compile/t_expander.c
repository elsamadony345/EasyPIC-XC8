#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile uint16_t result;
void main(void) {
    SPI1_Init(); Expander_Init_Advanced(&PORTB,1,1); Expander_Init(0);
    Expander_Write_Byte(0,0,0); result = Expander_Read_Byte(0,0);
    Expander_Set_DirectionPortA(0,0); Expander_Set_DirectionPortB(0,0);
    Expander_Set_DirectionPortAB(0,0);
    Expander_Set_Direction_PortA(0,0); Expander_Set_Direction_PortB(0,0);
    Expander_Set_Direction_PortAB(0,0);
    Expander_Set_PullUpsPortA(0,0); Expander_Set_PullUpsPortB(0,0);
    Expander_Set_PullUpsPortAB(0,0);
    Expander_Write_PortA(0,1); Expander_Write_PortB(0,2); Expander_Write_PortAB(0,0xa55a);
    result = Expander_Read_PortA(0); result = Expander_Read_PortB(0); result = Expander_Read_PortAB(0);
    while (1) { }
}
