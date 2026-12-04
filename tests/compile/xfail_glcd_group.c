/* EXPECT-ERROR: define all six control pins and their directions */
#define _XTAL_FREQ 20000000UL
#define GLCD_EN RB4_bit
#include "EasyPIC.h"
void main(void) {}
