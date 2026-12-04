/* EXPECT-ERROR: ep_conflict_pwm_frequency */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    PWM1_Init(5000); PWM2_Init(4000);
    while (1) { }
}
