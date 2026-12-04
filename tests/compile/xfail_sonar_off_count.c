/* EXPECT-ERROR: sonar_invalid_off_count */
#define _XTAL_FREQ 20000000UL
#define SONAR_OFF_COUNT 256
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
