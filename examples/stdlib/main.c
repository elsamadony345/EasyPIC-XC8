#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* RC6 to 9600 8N1 serial RX and common GND. Prints 511. */
void main(void) {
    char result[6];
    UART1_Init(9600);
    WordToStr(xtoi("1ff"), result);
    UART1_Write_Text(Ltrim(result));
    while (1) { }
}
