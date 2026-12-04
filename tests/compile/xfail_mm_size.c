/* EXPECT-ERROR: HEAP_SIZE must be 2 to 96 bytes */
#define _XTAL_FREQ 20000000UL
#define HEAP_SIZE 97
#include "EasyPIC.h"
void main(void){}
