/* EXPECT-ERROR: touch_select_two_different_adc_channels */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){ TP_Init(128,64,8,1); }
