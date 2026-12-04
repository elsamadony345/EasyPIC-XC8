#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* Slave address 7 echoes up to 3 bytes. MAX485 DI=RC6, RO=RC7, DE and /RE=RD2. */
void main(void) {
    unsigned char frame[6] = {0};
    UART1_Init(9600); RS485Slave_Init(7);
    while (1) {
        RS485Slave_Receive(frame);
        if (frame[4]) {
            frame[4] = 0;
            RS485Slave_Send(frame, frame[3]);
        }
    }
}
