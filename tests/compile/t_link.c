#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void __interrupt() isr(void) { Link_RxIsr(); }
void main(void) {
    unsigned char type, arg;
    DF_Init(10); Link_Init();
    (void)Link_Poll(&type, &arg);
}
