/* EXPECT-ERROR: ep_conflict_timer2 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    SPI1_Init_Advanced(_SPI_MASTER_TMR2, 0, 0, 0); PWM1_Init(5000);
    while (1) { }
}
