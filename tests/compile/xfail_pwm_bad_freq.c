/* EXPECT-ERROR: EasyPIC_check_pwm_frequency_out_of_range */
/* EXPECTED FAIL: 500 Hz is below the 1221 Hz minimum at 20 MHz. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { PWM1_Init(500); while (1) { } }
