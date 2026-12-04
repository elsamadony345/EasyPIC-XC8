/* EXPECT-ERROR: touch_dimensions_must_be_positive */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){ TP_Init(0,64,0,1); }
