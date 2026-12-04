/* EXPECT-ERROR: EasyPIC_check_i2c_clock_out_of_range */
/* EXPECTED FAIL: 5 MHz is not a valid I2C clock. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { I2C1_Init(5000000); while (1) { } }
