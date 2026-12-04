#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void __interrupt() isr(void) { Link_RxIsr(); }
void main(void) {
    unsigned char type, arg;
    TRISD = 0; PORTD = 0; TRISB0_bit = 0; RB0_bit = 0;
    Link_Init(); EP_INTCON.F7 = 1;
    while (1) {
        if (Link_Poll(&type, &arg)) { PORTD = arg; RB0_bit = !RB0_bit; }
    }
}
