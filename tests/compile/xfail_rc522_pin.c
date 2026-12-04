/* EXPECT-ERROR: ep_conflict_pin_RC2 */
#define _XTAL_FREQ 20000000UL

#include "EasyPIC.h"
void main(void) { RFID_Init(); PWM1_Start(); }
