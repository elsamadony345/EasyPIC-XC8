/* EXPECT-ERROR: s1d13700_dimensions_exceed_display_memory */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { S1D13700_Init(1600,240); }
