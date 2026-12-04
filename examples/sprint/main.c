/* Connect RC6 to TTL serial RX with common GND at 9600 8N1.
 * The PIC prints "-00042 00AB A OK 4000000000 OK 17". */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    char line[32];
    char label[] = "OK";
    UART1_Init(9600);
    sprintf(line, "%06d %04X %c %s %lu", -42, 0xABu, 'A', "OK", 4000000000UL);
    UART1_Write_Text(line);
    sprinti(line, " %s %u", label, 17u);
    UART1_Write_Text(line);
    while (1) { }
}
