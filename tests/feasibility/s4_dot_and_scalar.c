/* EXPECT-ERROR: assigning to 'volatile ep_reg8_t' */
/* Spike 4 (EXPECTED TO FAIL): dot syntax AND scalar assignment on the same name.
   Proves that a plain C header cannot give both PORTB.F1 and PORTB = 0xFF. */
#pragma config FOSC = HS, WDTE = OFF, PWRTE = ON, BOREN = ON, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#define _XTAL_FREQ 20000000UL
#include <xc.h>
typedef union {
    unsigned char value;
    struct { unsigned F0:1, F1:1, F2:1, F3:1, F4:1, F5:1, F6:1, F7:1; };
} ep_reg8_t;
extern volatile ep_reg8_t EP_PORTB __at(0x006);
#undef PORTB
#define PORTB EP_PORTB
void main(void) {
    PORTB.F1 = 1;
    PORTB = 0xFF;      /* <- must be rejected: assigning int to a union */
    while (1) { }
}
