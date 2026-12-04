#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned int reading;
void main(void) {
    ADC_Init();
    reading = ADC_Get_Sample(7);
    ADC_Init_Advanced(_ADC_AN0_ONLY);
    reading = ADC_Read(0);
    while (1) { }
}
