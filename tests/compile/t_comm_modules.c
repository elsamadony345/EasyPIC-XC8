/* Compile test: EEPROM, SPI, I2C and software UART (v0.4.0). */
#define _XTAL_FREQ 20000000UL
#define SOFT_UART_TX           RD7_bit
#define SOFT_UART_TX_Direction TRISD7_bit
#define SOFT_UART_RX           RD6_bit
#define SOFT_UART_RX_Direction TRISD6_bit
#include "EasyPIC.h"
volatile unsigned char sink;
void main(void) {
    char err;
    EEPROM_Write(0x10, 0x55); sink = EEPROM_Read(0x10);
    SPI1_Init(); SPI1_Write(0x80); sink = SPI1_Read(0);
    SPI1_Init_Advanced(_SPI_MASTER_OSC_DIV16, _SPI_DATA_SAMPLE_MIDDLE, _SPI_CLK_IDLE_LOW, _SPI_ACTIVE_2_IDLE);
    I2C1_Init(100000); I2C1_Init(400000);
    sink = I2C1_Start(); sink = I2C1_Wr(0xA0); I2C1_Repeated_Start(); sink = I2C1_Rd(0);
    sink = I2C1_Is_Idle(); sink = I2C1_Error(); I2C1_Stop();
    Soft_UART_Init(9600); Soft_UART_Write('A'); Soft_UART_Write_Text("ok");
    sink = (unsigned char)Soft_UART_Read(&err); sink = (unsigned char)err;
    while (1) { }
}
