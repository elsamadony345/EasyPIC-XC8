#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
#include <stdlib.h>

volatile int result;
volatile unsigned long uresult;
volatile long lresult;
volatile double decimal_result;
volatile int a, b;
char input[] = "-1a";

void main(void) {
    result = max(a, b);
    result = min(a, b);
    uresult = xtoi(input);
    result = abs(a);
    result = atoi(input);
    decimal_result = atof(input);
    lresult = atol(input);
    lresult = labs((long)a);
    result = div(a, 3).rem;
    lresult = ldiv((long)a, 3L).quot;
    uresult = uldiv((unsigned long)(unsigned int)a, 3UL).rem;
    srand((unsigned int)b);
    result = rand();
    while (1) { }
}
