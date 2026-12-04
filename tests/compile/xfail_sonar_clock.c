/* EXPECT-ERROR: sonar_clock_out_of_range */
#define _XTAL_FREQ 32768UL
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
