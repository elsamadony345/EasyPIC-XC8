/* RC0 selects the MFRC522, RC2 resets it. RC6 sends 9600 8N1. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    unsigned char uid[4], i;
    char hex[3];
    UART1_Init(9600);
    ByteToHex(RFID_Init(), hex);
    UART1_Write_Text(hex);
    UART1_Write_Text("\r\n");
    while (1) {
        if (RFID_GetCard(uid)) {
            for (i = 0; i < 4; ++i) {
                ByteToHex(uid[i], hex);
                UART1_Write_Text(hex);
            }
            UART1_Write_Text("\r\n");
        }
        Delay_ms(50);
    }
}
