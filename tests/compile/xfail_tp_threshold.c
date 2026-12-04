/* EXPECT-ERROR: touch_threshold_must_fit_the_10_bit_adc */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){ TP_Set_ADC_Threshold(1024); }
