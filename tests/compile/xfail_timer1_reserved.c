/* EXPECT-ERROR: ep_conflict_timer1 */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_RESERVE_TIMER1
#include "EasyPIC.h"
void main(void) {
    EP_CLAIM(timer1, ep_pwm);
    while (1) { }
}
