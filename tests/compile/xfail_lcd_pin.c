/* EXPECT-ERROR: ep_conflict_pin_RB4 */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_DOT_SYNTAX
#define SOFT_UART_RX PORTB.F4
#define SOFT_UART_RX_Direction TRISB.F4
#include "EasyPIC.h"
void main(void) {
    Soft_UART_Init(9600); Lcd_Init();
    while (1) { }
}
