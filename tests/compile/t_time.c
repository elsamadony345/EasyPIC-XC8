#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
static TimeStruct date = {0, 0, 0, 1, 0, 1, 2000}, out;
volatile int32_t epoch;
void main(void) {
    epoch = Time_dateToEpoch(&date);
    Time_epochToDate(epoch, &out);
    epoch = Time_dateDiff(&out, &date);
    while (1) { }
}
