#define _XTAL_FREQ 20000000UL
#define LINK_MODE LINK_SOFT_TX
#define SOFT_UART_TX RD7_bit
#define SOFT_UART_TX_Direction TRISD7_bit
#include "EasyPIC.h"
void main(void) {
    Link_Init();
    while (1) {
        Link_Send(0x41, 0x12);
        Delay_ms(500);
    }
}
