/* EXPECT-ERROR: ep_conflict_uart1_rx_protocol */
#define _XTAL_FREQ 20000000UL

#include "EasyPIC.h"
void main(void) { (void)fp_init(); Link_Init(); }
