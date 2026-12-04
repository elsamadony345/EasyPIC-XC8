#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
#include <ctype.h>

/* RC7 = serial RX, RC6 = TX, common GND, 9600 8N1. Type a letter to uppercase it. */
void main(void) {
    UART1_Init(9600);
    while (1) {
        if (UART1_Data_Ready()) {
            int ch = (unsigned char)UART1_Read();
            UART1_Write((char)toupper(ch));
        }
    }
}
