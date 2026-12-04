/* Connect RC6 to a 5 V-compatible TTL serial receiver, common GND, 9600 8N1.
 * The output is four lines: 00437, -03276, BEEF, and 123.4567. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    char out[14];
    UART1_Init(9600);
    WordToStrWithZeros(437, out); UART1_Write_Text(out); UART1_Write_Text("\r\n");
    IntToStrWithZeros(-3276, out); UART1_Write_Text(out); UART1_Write_Text("\r\n");
    WordToHex(0xBEEF, out); UART1_Write_Text(out); UART1_Write_Text("\r\n");
    FloatToStr(123.456789f, out); UART1_Write_Text(out); UART1_Write_Text("\r\n");
    while (1) { }
}
