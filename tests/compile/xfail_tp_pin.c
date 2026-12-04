/* EXPECT-ERROR: ep_conflict_pin_RC1 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){ PWM2_Init(5000); TP_Init(128,64,0,1); }
