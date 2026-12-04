/* EXPECT-ERROR: (1387) inline delay argument must be constant */
/* EXPECTED FAIL: Delay_ms needs a constant (use Vdelay_ms). */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { unsigned int t = PORTA; Delay_ms(t); while (1) { } }
