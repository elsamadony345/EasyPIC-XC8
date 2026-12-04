/* Spike 6: header-only design check - do unused static functions cost code
   or emit "function never called" warnings? */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#define _XTAL_FREQ 20000000UL
#include <xc.h>
static void unused_a(void) { PORTD = 0x11; __delay_ms(5); }
static unsigned char unused_b(unsigned char x) { return (unsigned char)(x * 3u + PORTA); }
static void used_c(void) { PORTB = 0x55; }
void main(void) { TRISB = 0; used_c(); while (1) { } }
