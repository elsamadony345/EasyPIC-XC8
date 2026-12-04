/* EXPECT-ERROR: ep_conflict_pin_RC2 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){PWM1_Init(5000);CANSPIInitialize(1,2,3,3,1,255);}
