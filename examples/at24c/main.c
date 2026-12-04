#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

/* The example uses two scratch bytes, at 0x003f and 0x0040. */
void main(void) {
    unsigned char bytes[2] = {0x5a, 0xc3};
    TRISB = 0; PORTB = 0;
    AT24C_Init();
    if (AT24C_Write(0x3f, bytes, 2)) {
        RB0_bit = 1; bytes[0] = bytes[1] = 0;
        if (AT24C_Read(0x3f, bytes, 2) && bytes[0] == 0x5a && bytes[1] == 0xc3) RB1_bit = 1;
    }
    while (1) { }
}
