/* EXPECT-ERROR: EasyPIC Sonar 2: define TRIG */
#define _XTAL_FREQ 20000000UL
#define SONAR_COUNT 2
#define SONAR_ECHO2 RB1_bit
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
