/* EXPECT-ERROR: ep_conflict_timer2 */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_RESERVE_TIMER2
#include "EasyPIC.h"
void main(void) {
    PWM1_Init(5000);
    while (1) { }
}
