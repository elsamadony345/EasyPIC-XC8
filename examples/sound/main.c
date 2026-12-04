#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* RB1 to the signal input of a powered passive piezo driver, common ground. */
void main(void) {
    Sound_Init(&PORTB, 1);
    while (1) {
        Sound_Play(1000, 100);
        Delay_ms(500);
    }
}
