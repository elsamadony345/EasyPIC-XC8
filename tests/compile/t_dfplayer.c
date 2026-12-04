#define _XTAL_FREQ 20000000UL
#define DF_QSIZE 32
#include "EasyPIC.h"
void main(void) {
    DF_Init(10); DF_Push(0); DF_Frame(0x0e, 0, 0); DF_Task(); DF_Flush();
    DF_SetVolume(15); DF_PlayTrack(2); DF_PlayMp3Folder(257);
}
