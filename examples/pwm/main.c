/* RC2 and RC1 produce complementary duty settings at the same 5 kHz. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    PWM1_Init(5000);
    PWM2_Init(5000);
    PWM1_Set_Duty(64);
    PWM2_Set_Duty(192);
    PWM1_Start();
    PWM2_Start();
    while (1) { }
}
