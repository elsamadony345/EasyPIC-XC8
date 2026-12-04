/* EXPECT-ERROR: sonar_invalid_on_count */
#define _XTAL_FREQ 20000000UL
#define SONAR_ON_COUNT 0
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
