/* Spike 9d: plain file-wide #pragma warning disable 520 (fallback). */
#define _XTAL_FREQ 20000000UL
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#include <xc.h>
#pragma warning disable 520
static void lib_unused(void) { PORTD = 0x11; __delay_ms(5); }
static void lib_used(void) { PORTB = 0x55; }
void main(void) { TRISB = 0; lib_used(); while (1) { } }
