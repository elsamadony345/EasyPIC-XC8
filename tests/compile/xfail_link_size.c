/* EXPECT-ERROR: LINK_QSIZE must be */
#define _XTAL_FREQ 20000000UL
#define LINK_QSIZE 3
#include "EasyPIC.h"
void main(void) {  }
