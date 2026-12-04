/* 8-LED chase on PORTC (the original university exercise).  EasyPIC-XC8 example (MIT)
 * Uses a RAM copy ("shadow") of the pattern: PORTC only ever receives a byte with
 * exactly one bit set, so the LEDs are never all off, and no read-modify-write.
 * RC6/RC7 are also the UART pins and RC3/RC4 the I2C pins: leave those modules off. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    unsigned char led = 0x01;
    TRISC = 0x00;
    while (1) {
        PORTC = led;
        Delay_ms(1000);
        led = (led == 0x80u) ? 0x01u : (unsigned char)(led << 1);
    }
}
