/* EXPECT-ERROR: ep_conflict_pin_RC7 */
#define _XTAL_FREQ 20000000UL
#define SOFT_UART_TX PORTC_F7
#define SOFT_UART_TX_Direction TRISC_F7
#include "EasyPIC.h"
void main(void) {
    Soft_UART_Init(9600); UART1_Init(9600);
    while (1) { }
}
