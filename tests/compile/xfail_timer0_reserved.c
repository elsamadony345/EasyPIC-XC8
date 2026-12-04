/* EXPECT-ERROR: ep_conflict_timer0 */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_RESERVE_TIMER0
#include "EasyPIC.h"
void main(void) {
    EP_CLAIM(timer0, ep_pwm);
    while (1) { }
}
