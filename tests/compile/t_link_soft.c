#define _XTAL_FREQ 20000000UL
#define SOFT_UART_TX RD7_bit
#define SOFT_UART_TX_Direction TRISD7_bit
#define LINK_MODE LINK_SOFT_TX
#include "EasyPIC.h"
void main(void) { Link_Init(); Link_Send(0x41, 0x12); }
