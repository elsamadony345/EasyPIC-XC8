/* EXPECT-ERROR: ep_conflict_pin_RD0 */
#define _XTAL_FREQ 20000000UL
#define SONAR_TRIG1 RD0_bit
#define SONAR_TRIG1_Direction TRISD0_bit
#define SONAR_ECHO1 RD0_bit
#define SONAR_ECHO1_Direction TRISD0_bit
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
