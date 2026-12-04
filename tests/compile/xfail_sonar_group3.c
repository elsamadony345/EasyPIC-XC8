/* EXPECT-ERROR: EasyPIC Sonar 3: define TRIG */
#define _XTAL_FREQ 20000000UL
#define SONAR_COUNT 3
#define SONAR_ECHO3 RB1_bit
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
