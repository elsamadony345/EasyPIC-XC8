/* PIC16F877A program-word access. DS39582C sections 3.5-3.6. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_FLASH_H
#define EASYPIC_FLASH_H
#include <stdint.h>

/* Byte-only unlock register, with no public bit aliases. */
extern volatile unsigned char EP_EECON2 __at(0x18d);

/* RD and WR each require two actual instruction slots before resuming. */
#define EP_FLASH_WAIT() do { __nop(); __nop(); } while (0)

/* XC8 internal call depth 0. Addresses count 14-bit program words. */
static uint16_t FLASH_Read(uint16_t address) {
    if (address >= 0x2000u) return 0x3fffu;
    while (EP_EECON1.F1) { }
    unsigned char gie = EP_INTCON.F7;
    EP_INTCON.F7 = 0;
    EP_EEADR.value = (unsigned char)address;
    EP_EEADRH.value = (unsigned char)(address >> 8);
    EP_EECON1.F7 = 1;
    EP_EECON1.F0 = 1;
    EP_FLASH_WAIT();
    uint16_t word = (uint16_t)(((uint16_t)(EP_EEDATH.value & 0x3fu) << 8) | EP_EEDATA.value);
    EP_INTCON.F7 = gie;
    return word;
}
#define FLASH_Read(addr) EP_CHECKED((FLASH_Read)(addr), EP_STATIC_CHECK( \
    __builtin_choose_expr(EP_IS_INTEGER_CONSTANT(addr), (unsigned long)(addr) < 0x2000UL, 1), flash_read_out_of_range))

#if defined(EASYPIC_FLASH_FIRST_WORD) != defined(EASYPIC_FLASH_END_WORD)
#error "EasyPIC flash: define both EASYPIC_FLASH_FIRST_WORD and EASYPIC_FLASH_END_WORD"
#elif defined(EASYPIC_FLASH_FIRST_WORD)
#if EASYPIC_FLASH_FIRST_WORD < 8 || EASYPIC_FLASH_END_WORD > 0x2000 || \
    EASYPIC_FLASH_END_WORD <= EASYPIC_FLASH_FIRST_WORD || \
    (EASYPIC_FLASH_FIRST_WORD & 3) || (EASYPIC_FLASH_END_WORD & 3)
#error "EasyPIC flash: reserve aligned four-word blocks after the reset and interrupt vectors"
#else
#ifdef __XC8
/* Each absolute const byte occupies one PIC program word. 'used' keeps this
 * psect even in an image with no table reads, preventing code placement here. */
static const unsigned char ep_flash_reservation[EASYPIC_FLASH_END_WORD - EASYPIC_FLASH_FIRST_WORD]
    __at(EASYPIC_FLASH_FIRST_WORD) __attribute__((used)) = {0};
#endif
#define EP_FLASH_WRITABLE(a) ((unsigned long)(a) >= EASYPIC_FLASH_FIRST_WORD && \
    (unsigned long)(a) < EASYPIC_FLASH_END_WORD && (((a) & 3u) == 0u))

/* XC8 internal call depth 0 for a RAM block, up to 1 for a ROM source. */
static void FLASH_Write(uint16_t address, const uint16_t *data) {
    if (!EP_FLASH_WRITABLE(address)) return;
    while (EP_EECON1.F1) { }
    unsigned char gie = EP_INTCON.F7;
    EP_INTCON.F7 = 0;
    EP_EECON1.F7 = 1; /* EEPGD */
    EP_EECON1.F2 = 1; /* WREN */
    for (unsigned char i = 0; i < 4u; ++i, ++address) {
        uint16_t word = data[i];
        EP_EEADRH.value = (unsigned char)(address >> 8);
        EP_EEADR.value = (unsigned char)address;
        EP_EEDATH.value = (unsigned char)((word >> 8) & 0x3fu);
        EP_EEDATA.value = (unsigned char)word;
        EP_EECON2 = 0x55;
        EP_EECON2 = 0xaa;
        EP_EECON1.F1 = 1;
        EP_FLASH_WAIT();
    }
    EP_EECON1.F2 = 0;
    EP_INTCON.F7 = gie;
}
#define FLASH_Write(addr,data) EP_CHECKED((FLASH_Write)((addr),(data)), EP_STATIC_CHECK( \
    __builtin_choose_expr(EP_IS_INTEGER_CONSTANT(addr), EP_FLASH_WRITABLE(addr), 1), flash_write_outside_aligned_application_region))
#endif
#else
#define FLASH_Write(addr,data) EP_STATIC_CHECK(0, flash_write_requires_application_region)
#endif
#endif
