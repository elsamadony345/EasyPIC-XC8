#define _XTAL_FREQ 20000000UL
#define SONAR_COUNT 4
#include "EasyPIC.h"
volatile unsigned int result;
void main(void) {
    Sonar_Init();
    result = Sonar_ReadMM(3);
    Sonar_Calibrate();
    Sonar_Update();
    result = Sonar_Present(3);
    result = Sonar_FloorMM(3);
}
