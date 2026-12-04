#define _XTAL_FREQ 20000000UL
#define AT24C_KBIT 512
#define AT24C_ADDRESS 0x57
#include "EasyPIC.h"
volatile unsigned char result;
void main(void) {
    unsigned char data = 0x42;
    AT24C_Init(); result = AT24C_Ready();
    result = AT24C_Write(65535u, &data, 1); result = AT24C_Read(65535u, &data, 1);
}
