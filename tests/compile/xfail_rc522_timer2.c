/* EXPECT-ERROR: ep_conflict_timer2 */
#define _XTAL_FREQ 20000000UL
#define RC522_SPI_CLOCK _SPI_MASTER_TMR2
#include "EasyPIC.h"
void main(void) { RFID_Init(); PWM2_Init(5000); }
