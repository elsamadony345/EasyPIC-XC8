/* EXPECT-ERROR: ep_conflict_uart1_protocol */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { DF_Init(0); (void)fp_init(); }
