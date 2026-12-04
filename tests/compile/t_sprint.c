#include <stdio.h>
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
char text[48];
char ram[] = "ram";
volatile int length;
void main(void) {
    length = sprintf(text, "%6d %u %x %04X %c %s", -32767, 65535u, 16u, 255u, 'A', ram);
    length = sprinti(text, "%s%%", "rom");
    length = sprintl(text, "%ld %lu", -2147483647L - 1L, 4294967295UL);
    while (1) { }
}
