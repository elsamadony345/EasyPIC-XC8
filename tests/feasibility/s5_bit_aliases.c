/* Spike 5: keep PORTB scalar (native) and add mikroC sbit-style names as macros.
   RB1_bit / TRISB1_bit are genuine mikroC spellings; PORTB_F1 is the close equivalent. */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#define _XTAL_FREQ 20000000UL
#include <xc.h>
#define RB1_bit     PORTBbits.RB1
#define TRISB1_bit  TRISBbits.TRISB1
#define PORTB_F1    PORTBbits.RB1
#define TRISB_F1    TRISBbits.TRISB1
volatile unsigned char sink;
void main(void) {
    TRISB1_bit = 0;
    TRISB = 0x00;
    PORTB = 0xFF;
    PORTB <<= 1;
    RB1_bit = 1;
    PORTB_F1 = 0;
    sink = PORTB_F1;
    while (1) { RB1_bit = !RB1_bit; }
}
