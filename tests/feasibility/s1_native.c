/* Spike 1: baseline - the user's coursework form, pure XC8. Must compile. */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#define _XTAL_FREQ 20000000UL
#include <xc.h>
void main(void) {
    unsigned char i;
    TRISB = 0x00;
    PORTB = 0x01;
    PORTB <<= 1;
    PORTB >>= 1;
    for (i = 0; i < 8; i++) PORTB = (unsigned char)(1u << i);
    PORTBbits.RB1 = 1;
    TRISBbits.TRISB1 = 0;
    while (1) { }
}
