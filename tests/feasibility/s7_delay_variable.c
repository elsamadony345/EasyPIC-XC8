/* EXPECT-ERROR: (1387) inline delay argument must be constant */
/* Spike 7 (EXPECTED TO FAIL): __delay_ms with a non-constant argument. */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#define _XTAL_FREQ 20000000UL
#include <xc.h>
volatile unsigned int t = 100;
void main(void) { while (1) { __delay_ms(t); } }
