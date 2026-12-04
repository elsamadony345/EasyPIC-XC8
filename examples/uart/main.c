/* Connect 5 V-compatible TTL serial TX to RC7, RX to RC6, and common GND.
 * At 9600 8N1 send a line ending in "END". The PIC echoes the received bytes
 * through END, or the first 15 bytes if the marker has not arrived. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    char text[16];
    UART1_Init(9600);
    while (1) {
        UART1_Read_Text(text, "END", sizeof text - 1u);
        UART1_Write_Text(text);
        UART1_Write('!');
    }
}
