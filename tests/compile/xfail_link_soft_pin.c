/* EXPECT-ERROR: configure SOFT_UART_TX */
#define _XTAL_FREQ 20000000UL
#define LINK_MODE LINK_SOFT_TX
#include "EasyPIC.h"
void main(void) {  }
