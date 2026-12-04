#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    SPI1_Init_Advanced(EP_PORTA.value, 0, 0, 0);
    while (1) { }
}
