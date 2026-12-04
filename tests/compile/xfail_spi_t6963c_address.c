/* EXPECT-ERROR: expander_address_must_be_0_to_7 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){ SPI_T6963C_Config(240,128,8,8,0,1,2,3); }
