/* EXPECT-ERROR: EasyPIC_check_baud_rate_error_over_2_percent */
/* EXPECTED FAIL: 115200 baud at 4 MHz is 8.5 % off. */
#define _XTAL_FREQ 4000000UL
#include "EasyPIC.h"
void main(void) { UART1_Init(115200); while (1) { } }
