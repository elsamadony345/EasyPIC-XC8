/* RC3/RC4 need pullups. Probe the 7-bit I2C address 0x50 without writing data. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    TRISB0_bit=0; TRISB1_bit=0; RB0_bit=RB1_bit=0;
    I2C1_Init(100000);
    unsigned char ack=!I2C1_Start() && !I2C1_Wr(0xa0);
    I2C1_Stop();
    if (ack && !I2C1_Error()) RB0_bit=1; else RB1_bit=1;
    while (1) { }
}
