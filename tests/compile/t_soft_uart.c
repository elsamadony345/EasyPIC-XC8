#define _XTAL_FREQ 20000000UL
#define SOFT_UART_TX RD1_bit
#define SOFT_UART_TX_Direction TRISD1_bit
#define SOFT_UART_RX RD0_bit
#define SOFT_UART_RX_Direction TRISD0_bit
#include "EasyPIC.h"

volatile char received;
void __interrupt() isr(void) { Soft_UART_Break(); INTCON_F1 = 0; }
void main(void) {
    char error;
    Soft_UART_Init(9600);
    Soft_UART_Write('A');
    Soft_UART_Write_Text("TX");
    received = Soft_UART_Read(&error);
    while (1) { }
}
