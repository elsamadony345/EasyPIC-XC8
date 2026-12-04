/* EXPECT-ERROR: r307_invalid_library_size */
#define _XTAL_FREQ 20000000UL
#define FP_LIB_SIZE 0
#include "EasyPIC.h"
void main(void) { (void)fp_init(); }
