/* EXPECT-ERROR: ep_conflict_pin_RD2 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { Soft_SPI_Init(); Man_Send(0); }
