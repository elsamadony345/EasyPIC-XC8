#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    unsigned char value, special, pressed;
    Ps2_Config();
    while (1) (void)Ps2_Key_Read(&value, &special, &pressed);
}
