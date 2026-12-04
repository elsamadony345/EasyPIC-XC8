/* Spike 2: replace PORTB/TRISB with a union object placed with __at().
   Tests whether PORTB.F1 / TRISB.F1 compile and generate BSF/BCF on 0x06/0x86. */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#define _XTAL_FREQ 20000000UL
#include <xc.h>
typedef union {
    unsigned char value;
    struct { unsigned F0:1, F1:1, F2:1, F3:1, F4:1, F5:1, F6:1, F7:1; };
} ep_reg8_t;
extern volatile ep_reg8_t EP_PORTB __at(0x006);
extern volatile ep_reg8_t EP_TRISB __at(0x086);
#undef PORTB
#undef TRISB
#define PORTB EP_PORTB
#define TRISB EP_TRISB
volatile unsigned char sink;
void main(void) {
    TRISB.F1 = 0;
    TRISB.value = 0x00;
    PORTB.F0 = 1; PORTB.F1 = 1; PORTB.F2 = 1; PORTB.F3 = 1;
    PORTB.F4 = 1; PORTB.F5 = 1; PORTB.F6 = 1; PORTB.F7 = 1;
    PORTB.F0 = 0; PORTB.F7 = 0;
    sink = PORTB.F3;          /* bit read */
    PORTB.value = 0xA5;       /* whole register via .value */
    PORTB.value <<= 1;
    while (1) { PORTB.F1 = !PORTB.F1; }
}
