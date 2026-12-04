/* EasyPIC-XC8: internal data EEPROM (256 bytes on the PIC16F877A, addresses 0..255).
 * SPDX-License-Identifier: MIT    Original implementation from the PIC16F87XA datasheet
 * (DS39582, section 3: Data EEPROM and Flash Program Memory).
 *
 *     EEPROM_Write(0x10, 42);              // starts a ~4 ms write (8 ms worst case)
 *     unsigned char v = EEPROM_Read(0x10);
 *
 * Same names and arguments as mikroC's EEPROM library. Differences:
 *  - both functions first wait for a write that is still running, so the mikroC habit of
 *    "Delay_ms(20) after every EEPROM_Write" is no longer required (it does no harm);
 *  - EEPROM_Write switches interrupts off only for the 5-instruction unlock sequence the
 *    datasheet requires, then restores GIE to what it was.
 * Endurance: about 1,000,000 writes per byte - do not write the same byte in a fast loop.
 * A blank (erased) chip reads 0xFF everywhere.                                        */
#ifndef EASYPIC_EEPROM_H
#define EASYPIC_EEPROM_H

/* Byte-only EEPROM/flash unlock register. */
extern volatile unsigned char EP_EECON2 __at(0x18d);

static void ep_eeprom_wait(void) {
    while (EP_EECON1.F1) { }             /* WR: previous write still in progress */
}

/* XC8 internal depth 1. */
static unsigned char EEPROM_Read(unsigned char address) {
    ep_eeprom_wait();
    EP_EEADR.value = address;
    EP_EECON1.F7 = 0;                    /* EEPGD = 0: data EEPROM, not program flash */
    EP_EECON1.F0 = 1;                    /* RD: data is in EEDATA on the next cycle */
    return EP_EEDATA.value;
}

/* XC8 internal depth 1. */
static void EEPROM_Write(unsigned char address, unsigned char data_) {
    unsigned char gie;
    ep_eeprom_wait();
    EP_EEADR.value = address;
    EP_EEDATA.value = data_;
    EP_EECON1.F7 = 0;                    /* EEPGD = 0 */
    EP_EECON1.F2 = 1;                    /* WREN */
    gie = EP_INTCON.F7;
    EP_INTCON.F7 = 0;                    /* the unlock sequence must not be interrupted */
    EP_EECON2 = 0x55;                       /* required sequence (datasheet example 3-2) */
    EP_EECON2 = 0xAA;
    EP_EECON1.F1 = 1;                    /* WR: start the write */
    EP_INTCON.F7 = gie;
    EP_EECON1.F2 = 0;                    /* WREN off: no accidental writes */
}

#endif
