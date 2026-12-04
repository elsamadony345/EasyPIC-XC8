#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    SPI1_Init(); PWM1_Init(5000);
    while (1) { }
}
