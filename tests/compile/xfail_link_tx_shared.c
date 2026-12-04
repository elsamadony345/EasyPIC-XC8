/* EXPECT-ERROR: ep_conflict_uart1_protocol */
#define _XTAL_FREQ 20000000UL
#define LINK_MODE LINK_UART_TX
#include "EasyPIC.h"
void main(void) { DF_Init(5); Link_Init(); }
