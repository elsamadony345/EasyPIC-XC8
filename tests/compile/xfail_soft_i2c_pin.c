/* EXPECT-ERROR: ep_conflict_pin_RD0 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { Soft_I2C_Start(); Motor_Init(); }
