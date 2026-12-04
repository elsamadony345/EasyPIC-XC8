/* Spike 9b: warning push/disable 520/pop around "library" code. The user's own unused
   function after the pop SHOULD still warn (we only want to silence the library). */
#define _XTAL_FREQ 20000000UL
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#include <xc.h>
#pragma warning push
#pragma warning disable 520
static void lib_unused(void) { PORTD = 0x11; __delay_ms(5); }
static void lib_used(void) { PORTB = 0x55; }
#pragma warning pop
static void user_unused(void) { PORTC = 1; }
void main(void) { TRISB = 0; lib_used(); while (1) { } }
