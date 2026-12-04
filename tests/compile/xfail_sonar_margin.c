/* EXPECT-ERROR: sonar_invalid_margin */
#define _XTAL_FREQ 20000000UL
#define SONAR_MARGIN_MM 65535UL
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
