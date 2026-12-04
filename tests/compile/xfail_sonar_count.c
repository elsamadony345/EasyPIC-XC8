/* EXPECT-ERROR: SONAR_COUNT must be */
#define _XTAL_FREQ 20000000UL
#define SONAR_COUNT 5
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
