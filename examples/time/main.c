#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* RB1 lights for the leap day at the end of February 2000. */
static volatile int32_t epoch = INT32_C(951782400);
void main(void) {
    TimeStruct date;
    Time_epochToDate(epoch, &date);
    TRISB1_bit = 0;
    RB1_bit = date.yy == 2000u && date.mo == 2u && date.md == 29u && date.wd == 1u;
    while (1) { }
}
