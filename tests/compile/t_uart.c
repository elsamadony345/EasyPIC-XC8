#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
char text[9];
void main(void) {
    UART1_Init(9600);
    UART1_Read_Text(text, "OK", 8);
    UART1_Write_Text(text);
    if (UART1_Data_Ready()) UART1_Write(UART1_Read());
    if (UART_Tx_Idle()) UART_Write('!');
    UART_Read_Text(text, "A", 8);
    UART_Write_Text(text);
    if (UART_Data_Ready()) UART_Write(UART_Read());
    while (!UART1_Tx_Idle()) { }
    while (1) { }
}
