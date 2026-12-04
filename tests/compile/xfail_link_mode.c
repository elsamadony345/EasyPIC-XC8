/* EXPECT-ERROR: choose LINK_UART_RX */
#define _XTAL_FREQ 20000000UL
#define LINK_MODE 9
#include "EasyPIC.h"
void main(void) {  }
