/* EXPECT-ERROR: ep_conflict_pin_RC0 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){TP_Init(20,20,0,1);Mmc_Init();}
