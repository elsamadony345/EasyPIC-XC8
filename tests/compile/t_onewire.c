#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned char pin = 2, reading;
void main(void) {
    if (!Ow_Reset(&PORTE, pin)) {
        Ow_Write(&PORTE, pin, 0x33);
        reading = Ow_Read(&PORTE, pin);
    }
    while (1) { }
}
