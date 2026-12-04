/* EXPECT-ERROR: pwm_frequency_out_of_range */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { PWM1_Init(2500001); }
