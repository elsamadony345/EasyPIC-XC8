/* EXPECT-ERROR: TX pin and direction */
#define _XTAL_FREQ 20000000UL
#define SOFT_UART_TX_Direction TRISD1_bit
#include "EasyPIC.h"
void main(void) {

    while (1) { }
}
