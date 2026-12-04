/* EXPECT-ERROR: r307_invalid_retry_count */
#define _XTAL_FREQ 20000000UL
#define FP_TRIES 256
#include "EasyPIC.h"
void main(void) { (void)fp_init(); }
