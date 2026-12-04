/* Four-byte, one-way framed UART link. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_LINK_H
#define EASYPIC_LINK_H
#include "detail/driver_state.h"
#define LINK_UART_RX 1
#define LINK_UART_TX 2
#define LINK_SOFT_TX 3
#ifndef LINK_MODE
#define LINK_MODE LINK_UART_RX
#endif
#ifndef LINK_BAUD
#define LINK_BAUD 9600UL
#endif
#define LINK_START 0xaau
#define LINK_CHECK(type, arg) ((unsigned char)((type) ^ (arg) ^ 0x55u))

#if LINK_MODE == LINK_UART_RX
#ifndef LINK_QSIZE
#define LINK_QSIZE 16
#endif
#if LINK_QSIZE != 8 && LINK_QSIZE != 16 && LINK_QSIZE != 32
#error "EasyPIC Link: LINK_QSIZE must be 8, 16 or 32"
#endif
/* DFPlayer's transmitter and this receiver may share UART1 at 9600. */
#define EP_LINK_RESOURCES EP_UART_RESOURCES; EP_CLAIM(uart1_rx_protocol, ep_link); \
    EP_CLAIM_IF(uart1_protocol, ep_link, (LINK_BAUD) != 9600UL)
typedef struct {
    volatile unsigned char queue[LINK_QSIZE], head, tail, lost;
    unsigned char stage, type, arg;
} ep_link_state_t;
EP_DECLARE_STATE(ep_link_state_t, ep_link_state);
static void ep_link_reserve(void) {
#if LINK_QSIZE == 8
    EP_RESERVE_STATE(ep_link_state, 14);
#elif LINK_QSIZE == 16
    EP_RESERVE_STATE(ep_link_state, 22);
#else
    EP_RESERVE_STATE(ep_link_state, 38);
#endif
}
static void ep_link_init(unsigned char divisor, unsigned char high_speed) {
    EP_PIE1.F5 = 0;
    if (!EP_RCSTA.F7 || !EP_RCSTA.F4 || EP_TXSTA.F4 ||
        EP_TXSTA.F2 != high_speed || EP_SPBRG.value != divisor)
        ep_uart1_init(divisor, high_speed);
    ep_link_state.head = ep_link_state.tail = ep_link_state.lost = ep_link_state.stage = 0;
    EP_PIE1.F5 = 1;
    EP_INTCON.F6 = 1;
}
/* XC8 internal depth 1. An already configured receiver keeps its FIFO. */
#define Link_Init() EP_CHECKED((ep_link_reserve(), ep_link_init((unsigned char)EP_UART_SPBRG(LINK_BAUD), EP_UART_HIGH(LINK_BAUD))), \
    EP_LINK_RESOURCES; EP_STATIC_CHECK(EP_UART_OK(LINK_BAUD), baud_rate_error_over_2_percent))

/* XC8 ISR expansion: zero calls. Reading RCREG removes one byte from the FIFO. */
#define Link_RxIsr() do { \
    EP_LINK_RESOURCES; \
    if (EP_PIE1.F5 && EP_PIR1.F5) { \
        unsigned char ep_byte, ep_next; \
        if (EP_RCSTA.F1) { \
            ep_link_state.lost = 1; EP_RCSTA.F4 = 0; EP_RCSTA.F4 = 1; \
        } else { \
            if (EP_RCSTA.F2) ep_link_state.lost = 1; \
            ep_byte = EP_RCREG.value; \
            ep_next = (ep_link_state.head + 1u) & (LINK_QSIZE - 1u); \
            if (ep_next == ep_link_state.tail) ep_link_state.lost = 1; \
            if (!ep_link_state.lost) { \
                ep_link_state.queue[ep_link_state.head] = ep_byte; ep_link_state.head = ep_next; \
            } \
        } \
    } \
} while (0)

static unsigned char ep_link_poll(unsigned char *type, unsigned char *arg) {
    unsigned char b, enabled;
    for (;;) {
        enabled = EP_PIE1.F5;
        EP_PIE1.F5 = 0;
        if (ep_link_state.lost) {
            ep_link_state.tail = ep_link_state.head;
            ep_link_state.stage = ep_link_state.lost = 0;
        }
        if (ep_link_state.tail == ep_link_state.head) {
            EP_PIE1.F5 = enabled;
            return 0;
        }
        b = ep_link_state.queue[ep_link_state.tail];
        ep_link_state.tail = (ep_link_state.tail + 1u) & (LINK_QSIZE - 1u);
        EP_PIE1.F5 = enabled;
        switch (ep_link_state.stage) {
        case 0: if (b == LINK_START) ep_link_state.stage = 1; break;
        case 1: ep_link_state.type = b; ep_link_state.stage = 2; break;
        case 2: ep_link_state.arg = b; ep_link_state.stage = 3; break;
        default:
            if (b == LINK_CHECK(ep_link_state.type, ep_link_state.arg)) {
                *type = ep_link_state.type; *arg = ep_link_state.arg;
                ep_link_state.stage = 0;
                return 1;
            }
            /* Keep the longest suffix beginning with a possible start. */
            if (ep_link_state.type == LINK_START) {
                ep_link_state.type = ep_link_state.arg; ep_link_state.arg = b;
            } else if (ep_link_state.arg == LINK_START) {
                ep_link_state.type = b; ep_link_state.stage = 2;
            } else {
                ep_link_state.stage = (b == LINK_START);
            }
        }
    }
}
/* XC8 internal depth 0. */
#define Link_Poll(type, arg) EP_CHECKED((ep_link_reserve(), ep_link_poll(type, arg)), EP_LINK_RESOURCES)

#elif LINK_MODE == LINK_UART_TX || LINK_MODE == LINK_SOFT_TX
#if LINK_MODE == LINK_SOFT_TX
#ifndef SOFT_UART_TX
#error "EasyPIC Link: configure SOFT_UART_TX and its direction for LINK_SOFT_TX"
#else
#define EP_LINK_WRITE(v) (Soft_UART_Write)((char)(v))
#define EP_LINK_TX_CLAIM EP_SOFT_TX_CLAIM
/* XC8 macro calls one leaf to configure the software UART pins. */
#define Link_Init() Soft_UART_Init(LINK_BAUD)
#endif
#else
#define EP_LINK_WRITE(v) UART1_Write((char)(v))
#define EP_LINK_TX_CLAIM EP_UART_RESOURCES; EP_CLAIM(uart1_protocol, ep_link)
/* XC8 macro calls one leaf to configure the hardware UART. */
#define Link_Init() do { EP_LINK_TX_CLAIM; UART1_Init(LINK_BAUD); } while (0)
#endif
#ifdef EP_LINK_WRITE
static void ep_link_send(unsigned char type, unsigned char arg) {
    EP_LINK_WRITE(LINK_START); EP_LINK_WRITE(type); EP_LINK_WRITE(arg); EP_LINK_WRITE(LINK_CHECK(type, arg));
}
/* XC8 internal depth 1. */
#define Link_Send(type, arg) EP_CHECKED(ep_link_send(type, arg), EP_LINK_TX_CLAIM)
#endif
#else
#error "EasyPIC Link: choose LINK_UART_RX, LINK_UART_TX or LINK_SOFT_TX"
#endif
#endif
