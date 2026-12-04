/* Single-TU module storage for XC8 on banked PICs. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_DRIVER_STATE_H
#define EASYPIC_DRIVER_STATE_H

/* XC8 4.00 allocates even unreferenced C statics at -O0 and -O2. Give each
 * driver a named RAM psect. Its base label occupies no bytes. The assembler
 * reserves storage only when the function containing EP_RESERVE_STATE is
 * emitted. Initialize the fields explicitly before reading them. */
#ifdef __XC8
#define EP_DECLARE_STATE(type, name) \
    extern type name; \
    asm("PSECT ram_" #name ",global,class=RAM,space=1,delta=1,noexec\n" \
        "GLOBAL _" #name "\n_" #name ":")
#define EP_RESERVE_STATE(name, bytes) do { \
    EP_STATIC_CHECK(sizeof(name) == (bytes), driver_state_size_mismatch); \
    asm("PSECT ram_" #name "\nORG 0\nDS " #bytes); \
} while (0)
#define EP_STATE_OWNER __attribute__((noinline))
#else
#define EP_DECLARE_STATE(type, name) static type name
#define EP_RESERVE_STATE(name, bytes) ((void)0)
#define EP_STATE_OWNER
#endif
#endif
