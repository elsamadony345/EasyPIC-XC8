/* Spike 9a: does `static inline` avoid warning (520) "function never called"? */
#define _XTAL_FREQ 20000000UL
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#include <xc.h>
static inline void lib_unused(void) { PORTD = 0x11; __delay_ms(5); }
static inline void lib_used(void) { PORTB = 0x55; }
void main(void) { TRISB = 0; lib_used(); lib_used(); while (1) { } }
