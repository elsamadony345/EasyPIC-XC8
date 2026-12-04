/* EXPECT-ERROR: sonar_invalid_fallback */
#define _XTAL_FREQ 20000000UL
#define SONAR_FALLBACK_MM 0
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
