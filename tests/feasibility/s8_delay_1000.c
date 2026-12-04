/* Spike 8: largest delay used in the demos (1 s at 20 MHz = 5,000,000 cycles). */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#define _XTAL_FREQ 20000000UL
#include <xc.h>
void main(void) { TRISB = 0; while (1) { PORTB ^= 1; __delay_ms(1000); } }
