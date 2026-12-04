/* EXPECT-ERROR: t6963c_dimensions_exceed_controller_memory */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){ SPI_T6963C_Config(2040,255,8,0,0,1,2,3); }
