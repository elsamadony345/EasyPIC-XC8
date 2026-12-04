#define _XTAL_FREQ 20000000UL
#define LINK_MODE LINK_UART_TX
#include "EasyPIC.h"
void main(void) { Link_Init(); Link_Send(0x41, 0x12); }
