/* A 5 kHz PWM output and the SPI bus operate at the same time. Connect RC2
 * through a 330 ohm resistor and LED to ground. It stays at half brightness.
 * A logic analyzer on RC3/RC5 shows byte A5 every 100 ms, SPI mode 0. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    SPI1_Init();
    PWM1_Init(5000);
    PWM1_Set_Duty(128);
    PWM1_Start();
    while (1) {
        SPI1_Write(0xA5);
        Delay_ms(100);
    }
}
