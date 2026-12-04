#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* One externally powered DS18B20, DQ=RD0 with 4.7 kOhm pull-up.
 * RB1 lights at 25 C or warmer after a valid scratchpad. */
static unsigned char scratchpad_crc(const unsigned char *s) {
    unsigned char crc = 0;
    for (unsigned char n = 0; n < 8u; ++n) {
        unsigned char byte = s[n];
        for (unsigned char bit = 0; bit < 8u; ++bit) {
            unsigned char feedback = (crc ^ byte) & 1u;
            crc >>= 1;
            if (feedback) crc ^= 0x8cu;
            byte >>= 1;
        }
    }
    return crc;
}
void main(void) {
    unsigned char data[9];
    TRISB1_bit = 0;
    while (1) {
        RB1_bit = 0;
        if (!Ow_Reset(&PORTD, 0)) {
            Ow_Write(&PORTD, 0, 0xcc);
            Ow_Write(&PORTD, 0, 0x44);
            Delay_ms(750);
            if (!Ow_Reset(&PORTD, 0)) {
                Ow_Write(&PORTD, 0, 0xcc);
                Ow_Write(&PORTD, 0, 0xbe);
                for (unsigned char i = 0; i < 9u; ++i) data[i] = Ow_Read(&PORTD, 0);
                int16_t raw = (int16_t)(((uint16_t)data[1] << 8) | data[0]);
                RB1_bit = scratchpad_crc(data) == data[8] && raw >= 25 * 16;
            }
        }
        Delay_ms(250);
    }
}
