#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    DF_Init(18);
    DF_PlayMp3Folder(1);
    while (1) DF_Task();
}
