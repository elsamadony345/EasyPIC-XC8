/* Wire a 10 kΩ pot between VDD and GND, wiper to AN0. Put an LED and 330 Ω
 * from RB1 to GND. The LED comes on at the midpoint of the pot's travel. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    TRISA0_bit = 1;
    TRISB1_bit = 0;
    ADC_Init_Advanced(_ADC_AN0_ONLY);
    while (1) {
        RB1_bit = ADC_Get_Sample(0) >= 512u;
        Delay_ms(10);
    }
}
