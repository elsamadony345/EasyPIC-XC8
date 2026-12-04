/* Spike 9c: does __attribute__((unused)) avoid warning (520)? */
#define _XTAL_FREQ 20000000UL
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#include <xc.h>
__attribute__((unused)) static void lib_unused(void) { PORTD = 0x11; __delay_ms(5); }
static void lib_used(void) { PORTB = 0x55; }
void main(void) { TRISB = 0; lib_used(); while (1) { } }
