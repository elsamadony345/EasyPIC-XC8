/* EXPECT-ERROR: #define _XTAL_FREQ */
/* EXPECTED FAIL: _XTAL_FREQ missing -> friendly #error. */
#include "EasyPIC.h"
void main(void) { while (1) { } }
