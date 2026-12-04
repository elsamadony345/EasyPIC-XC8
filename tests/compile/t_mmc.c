#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    unsigned char block[16];
    if (!Mmc_Init()) {
        Mmc_Read_Cid(block); Mmc_Read_Csd(block);
        if (!Mmc_Read_Start(1)) { Mmc_Read_Chunk(block,16); Mmc_Read_End(); }
        if (!Mmc_Write_Start(2)) {
            for (unsigned char n=0;n<32u;++n) Mmc_Write_Chunk(block,16);
            Mmc_Write_End();
        }
    }
    while (1) { }
}
