#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    unsigned char payload[8]={0x50,0x49};
    SPI1_Init();
    CANSPIInitialize(1,2,3,3,1,_CANSPI_CONFIG_DEFAULT);
    CANSPISetOperationMode(_CANSPI_MODE_LOOP,1);
    CANSPIWrite(0x321,payload,2,_CANSPI_TX_STD_FRAME);
    unsigned long id; unsigned char count,flags;
    CANSPISetOperationMode(_CANSPI_MODE_CONFIG,0);
    CANSPISetBaudRate(1,2,3,3,1,_CANSPI_CONFIG_DEFAULT);
    CANSPISetMask(0,0x7ff,_CANSPI_CONFIG_STD_MSG);
    CANSPISetFilter(0,0x321,_CANSPI_CONFIG_STD_MSG);
    count=CANSPIGetOperationMode();
    TRISB0_bit=0;
    for (;;) if (CANSPIRead(&id,payload,&count,&flags))
        RB0_bit=(id==0x321 && count==2 && payload[1]==0x49);
}
