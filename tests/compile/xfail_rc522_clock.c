/* EXPECT-ERROR: rc522_spi_clock_invalid */
#define _XTAL_FREQ 20000000UL
#define RC522_SPI_CLOCK 4
#include "EasyPIC.h"
void main(void) { RFID_Init(); }
