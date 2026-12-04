#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    PWM1_Init(2500000); PWM1_Init(5000); PWM1_Init(4000); PWM1_Start();
    while (1) { }
}
