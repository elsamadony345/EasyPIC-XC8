#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned char received;
void main(void) {
    unsigned char error;
    Man_Send_Init(); Man_Send(0x55);
    if (!Man_Receive_Init()) received = Man_Receive(&error);
    received = Man_Synchro();
    Man_Break();
    while (1) { }
}
