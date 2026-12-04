#define _XTAL_FREQ 20000000UL
#define RC522_SPI_CLOCK _SPI_MASTER_OSC_DIV16
#define RC522_CS RD0_bit
#define RC522_CS_Direction TRISD0_bit
#define RC522_RST RD1_bit
#define RC522_RST_Direction TRISD1_bit
#include "EasyPIC.h"

volatile unsigned char result;
void main(void) {
    unsigned char uid[4], reply[5], request = 0x26, n = sizeof reply;
    result = RFID_Init();
    RC522_Init();
    RC522_AntennaOn();
    result = RC522_Read(0x37);
    RC522_Write(0x15, 0x40);
    result = RC522_Transceive(&request, 1, reply, &n, 7);
    result = RC522_Request(reply);
    result = RC522_Anticoll(uid);
    result = RFID_GetCard(uid);
    while (1) { }
}
