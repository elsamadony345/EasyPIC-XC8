#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
unsigned char packet[7];
void main(void) {
    UART1_Init(9600); RS485Master_Init();
    RS485Master_Send(packet,3,7); RS485Master_Receive(packet);
    RS485Slave_Init(7); RS485Slave_Receive(packet); RS485Slave_Send(packet,3);
    while (1) { }
}
