#define _XTAL_FREQ 20000000UL
#define MOTOR_USE_MOTOR2
#include "EasyPIC.h"
void main(void) {
    Motor_Init();
    Motor1_Set(-100); Motor1_Forward(50); Motor1_Reverse(50); Motor1_Brake(); Motor1_Stop();
    Motor2_Set(100); Motor2_Forward(50); Motor2_Reverse(50); Motor2_Brake(); Motor2_Stop();
    while (1) { }
}
