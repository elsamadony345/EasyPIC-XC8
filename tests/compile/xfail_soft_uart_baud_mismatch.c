/* EXPECT-ERROR: EasyPIC_check_soft_uart_baud_must_equal_SOFT_UART_BAUD_and_be_in_range */
/* EXPECTED FAIL: Soft_UART_Init(19200) but SOFT_UART_BAUD is the default 9600. */
#define _XTAL_FREQ 20000000UL
#define SOFT_UART_TX           RD7_bit
#define SOFT_UART_TX_Direction TRISD7_bit
#include "EasyPIC.h"
void main(void) { Soft_UART_Init(19200); while (1) { } }
