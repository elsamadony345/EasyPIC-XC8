/* EXPECT-ERROR: spi_t6963c_control_bits_must_be_distinct_and_within_port */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){ SPI_T6963C_Config(240,128,8,0,0,0,1,2); }
