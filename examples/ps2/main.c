#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* RD0 data, RD1 clock. Type on a PS/2 keyboard to send ASCII at 9600 8N1 on RC6. */
void main(void) {
    unsigned char key, special, down;
    Ps2_Config(); UART1_Init(9600);
    while (1) {
        if (Ps2_Key_Read(&key, &special, &down) && down && !special) UART1_Write((char)key);
    }
}
