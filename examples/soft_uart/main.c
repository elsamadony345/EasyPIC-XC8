/* 9600 8N1 TTL serial: source TX to RD0, receiver RX to RD1, common GND.
 * Pull RB0 up with 10 kΩ and wire a push-button to ground. Received bytes echo;
 * pressing the button during the receive wait transmits an exclamation mark. */
#define _XTAL_FREQ 20000000UL
#define SOFT_UART_TX RD1_bit
#define SOFT_UART_TX_Direction TRISD1_bit
#define SOFT_UART_RX RD0_bit
#define SOFT_UART_RX_Direction TRISD0_bit
#include "EasyPIC.h"

void __interrupt() isr(void) {
    if (INTCON_F1) {
        Soft_UART_Break();
        INTCON_F1 = 0;
    }
}

void main(void) {
    char error, value;
    Soft_UART_Init(9600);
    TRISB0_bit = 1;
    OPTION_REG_F6 = 0;
    INTCON_F1 = 0;
    INTCON_F4 = 1;
    INTCON_F7 = 1;
    while (1) {
        value = Soft_UART_Read(&error);
        if (!error) Soft_UART_Write(value);
        else if ((unsigned char)error == 255u) Soft_UART_Write('!');
    }
}
