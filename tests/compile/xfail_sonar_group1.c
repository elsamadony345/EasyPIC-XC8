/* EXPECT-ERROR: EasyPIC Sonar 1: define TRIG */
#define _XTAL_FREQ 20000000UL
#define SONAR_COUNT 1
#define SONAR_ECHO1 RB1_bit
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
