#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
#include <string.h>

/* RC6 to 9600 8N1 serial RX and common GND. Prints "blue". */
void main(void) {
    char input[] = "id,blue";
    char *value = strchr(input, ',');
    UART1_Init(9600);
    if (value) UART1_Write_Text(value + 1);
    while (1) { }
}
