/* EXPECT-ERROR: assigning to 'volatile ep_reg8_t' */
/* EXPECTED FAIL: in dot mode the whole-byte form PORTB = 0xFF is not valid C. */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_DOT_SYNTAX
#include "EasyPIC.h"
void main(void) { PORTB.F1 = 1; PORTB = 0xFF; while (1) { } }
