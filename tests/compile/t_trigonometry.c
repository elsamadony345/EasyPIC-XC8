#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned int degrees;
volatile int result;
void main(void) {
    result = sinE3(degrees);
    result = cosE3(degrees);
    while (1) { }
}
