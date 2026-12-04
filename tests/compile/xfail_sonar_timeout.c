/* EXPECT-ERROR: sonar_invalid_echo_timeout */
#define _XTAL_FREQ 20000000UL
#define SONAR_ECHO_TIMEOUT_US 50001UL
#include "EasyPIC.h"
void main(void) { Sonar_Init(); }
