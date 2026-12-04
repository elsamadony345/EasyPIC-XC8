#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* RD3 input, RD2 output. Echo one valid frame and display the byte on PORTB. */
void main(void) {
    unsigned char error;
    TRISB = 0; Man_Send_Init();
    while (Man_Receive_Init()) { }
    unsigned char byte = Man_Receive(&error);
    if (!error) { PORTB = byte; Man_Send(byte); }
    while (1) { }
}
