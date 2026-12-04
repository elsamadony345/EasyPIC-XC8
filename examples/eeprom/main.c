/* This example writes data EEPROM address 0x10 once per reset. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    TRISB0_bit=0; RB0_bit=0;
    EEPROM_Write(0x10,0x5a);
    RB0_bit=(EEPROM_Read(0x10)==0x5a);
    while (1) { }
}
