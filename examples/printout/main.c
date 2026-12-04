#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
static void serial(char c) { UART1_Write((unsigned char)c); }
void main(void) {
    UART1_Init(9600);
    PrintOut(serial,"ID=%04X count=%ld%%",42u,-7L);
    while (1) { }
}
