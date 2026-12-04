/* UART at 9600 8N1: greeting, then echo every byte back.   EasyPIC-XC8 example (MIT)
 * Wiring: RC6 = TX -> RX of USB-serial (or SimulIDE "Serial Port"/"Serial Term"),
 *         RC7 = RX <- TX, common GND. Blinks RB1 on every received byte.         */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    char c;
    TRISB1_bit = 0;
    UART1_Init(9600);
    Delay_ms(100);                       /* let the receiver side settle */
    UART1_Write_Text("EasyPIC UART ready\r\n");

    while (1) {
        if (UART1_Data_Ready()) {
            c = UART1_Read();
            UART1_Write(c);
            RB1_bit = !RB1_bit;
        }
    }
}
