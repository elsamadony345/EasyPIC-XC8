/* EXPECT-ERROR: EasyPIC Sonar 4: define TRIG */
#define _XTAL_FREQ 20000000UL
#define SONAR_COUNT 4
#define SONAR_ECHO4 RB1_bit
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
