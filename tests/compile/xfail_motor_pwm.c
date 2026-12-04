/* EXPECT-ERROR: ep_conflict_timer2 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    Motor_Init(); PWM2_Set_Duty(10);
    while (1) { }
}
