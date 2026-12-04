/* Spike 3: union via pointer cast to the SFR address (no new symbol). */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#define _XTAL_FREQ 20000000UL
#include <xc.h>
typedef union {
    unsigned char value;
    struct { unsigned F0:1, F1:1, F2:1, F3:1, F4:1, F5:1, F6:1, F7:1; };
} ep_reg8_t;
#undef PORTB
#undef TRISB
#define PORTB (*(volatile ep_reg8_t *)0x006)
#define TRISB (*(volatile ep_reg8_t *)0x086)
volatile unsigned char sink;
void main(void) {
    TRISB.F1 = 0;
    PORTB.F1 = 1;
    PORTB.F7 = 1;
    sink = PORTB.F3;
    PORTB.value = 0x5A;
    while (1) { PORTB.F1 = !PORTB.F1; }
}
