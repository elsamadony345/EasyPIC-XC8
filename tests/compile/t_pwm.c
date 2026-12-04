#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    PWM2_Init(5000);
    PWM1_Init(5000); PWM1_Set_Duty(128); PWM1_Start(); PWM2_Set_Duty(10); PWM2_Start(); PWM1_Stop(); PWM2_Stop();
    while (1) { }
}
