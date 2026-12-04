/* EasyPIC-XC8: shared types. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_TYPES_H
#define EASYPIC_TYPES_H

/* One 8-bit special function register, viewable as a byte or as single bits.
 * XC8 allocates bit-fields starting at the least-significant bit, which is the
 * same assumption Microchip's own PORTBbits/TRISBbits definitions rely on. */
typedef union {
    unsigned char value;
    struct {
        unsigned F0 : 1;
        unsigned F1 : 1;
        unsigned F2 : 1;
        unsigned F3 : 1;
        unsigned F4 : 1;
        unsigned F5 : 1;
        unsigned F6 : 1;
        unsigned F7 : 1;
    };
    struct {
        unsigned B0 : 1;
        unsigned B1 : 1;
        unsigned B2 : 1;
        unsigned B3 : 1;
        unsigned B4 : 1;
        unsigned B5 : 1;
        unsigned B6 : 1;
        unsigned B7 : 1;
    };
} ep_reg8_t;

/* Compile-time check usable inside a function body (C99, no _Static_assert needed).
 * Fails to compile with the message text visible in the error, e.g.
 *   "size of array 'EasyPIC_check_baud_error_over_3_percent' is negative". */
#define EP_STATIC_CHECK(cond, msg) \
    do { typedef char EasyPIC_check_##msg[(cond) ? 1 : -1]; (void)sizeof(EasyPIC_check_##msg); } while (0)

#endif
