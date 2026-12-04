/* R307/ZFM command and acknowledgement packets over the PIC hardware USART.
 * Packet lengths include the two checksum octets. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_R307_H
#define EASYPIC_R307_H
#include "detail/driver_state.h"

#define FP_OK        0x00u
#define FP_NO_FINGER 0x02u
#define FP_NOT_FOUND 0x09u
#define FP_DIFFERENT 0x0au
#define FP_BAD_ID    0x0bu
#define FP_BAD_REPLY 0xfeu
#define FP_TIMEOUT   0xffu
#ifndef FP_LIB_SIZE
#define FP_LIB_SIZE 1000u
#endif
#ifndef FP_PASSWORD
#define FP_PASSWORD 0UL
#endif
#ifndef FP_ADDRESS
#define FP_ADDRESS 0xffffffffUL
#endif
#ifndef FP_TRIES
#define FP_TRIES 100u
#endif
#define FP_T_BYTE  200u
#define FP_T_REPLY 20000u

typedef struct {
    unsigned char command[8], reply[8], received;
    unsigned int score;
} ep_fp_state_t;
EP_DECLARE_STATE(ep_fp_state_t, ep_fp_state);
static void ep_fp_reserve(void) {
    EP_STATIC_CHECK(FP_LIB_SIZE >= 1 && FP_LIB_SIZE <= 65535UL, r307_invalid_library_size);
    EP_STATIC_CHECK(FP_TRIES >= 1 && FP_TRIES <= 255, r307_invalid_retry_count);
    EP_RESERVE_STATE(ep_fp_state, 19);
}


#ifndef EP_FP_READY
#define EP_FP_READY() EP_PIR1.F5
#define EP_FP_READ() EP_RCREG.value
#define EP_FP_WRITE(v) do { while (!EP_PIR1.F4) { } EP_TXREG.value = (unsigned char)(v); } while (0)
#endif
#define EP_FP_RECOVER() do { if (EP_RCSTA.F1) { EP_RCSTA.F4 = 0; EP_RCSTA.F4 = 1; } } while (0)
#define EP_FP_ADDRESS0 ((unsigned char)((unsigned long)FP_ADDRESS >> 24))
#define EP_FP_ADDRESS1 ((unsigned char)((unsigned long)FP_ADDRESS >> 16))
#define EP_FP_ADDRESS2 ((unsigned char)((unsigned long)FP_ADDRESS >> 8))
#define EP_FP_ADDRESS3 ((unsigned char)FP_ADDRESS)

/* XC8 internal depth 0. */
static void ep_fp_send(unsigned char n) {
    unsigned char i, octet;
    unsigned int sum = 3u + n;
    if (!n || n > sizeof(ep_fp_state.command)) return;
    for (i = 0; i < n + 11u; ++i) {
        switch (i) {
        case 0: octet = 0xef; break;
        case 1: case 6: octet = 1; break;
        case 2: octet = EP_FP_ADDRESS0; break;
        case 3: octet = EP_FP_ADDRESS1; break;
        case 4: octet = EP_FP_ADDRESS2; break;
        case 5: octet = EP_FP_ADDRESS3; break;
        case 7: octet = 0; break;
        case 8: octet = n + 2u; break;
        default:
            if (i < n + 9u) {
                octet = ep_fp_state.command[i - 9u];
                sum += octet;
            } else if (i == n + 9u) {
                octet = (unsigned char)(sum >> 8);
            } else {
                octet = (unsigned char)sum;
            }
        }
        EP_FP_WRITE(octet);
    }
}

/* XC8 internal depth 0. Only discard bytes already in the two-byte FIFO. */
static void ep_fp_flush(void) {
    unsigned char i;
    EP_FP_RECOVER();
    for (i = 0; i < 2 && EP_FP_READY(); ++i) (void)EP_FP_READ();
}

/* Share the bounded poll with the parser without consuming a return slot. */
#define EP_FP_WAIT(ticks, expired) do { \
    EP_FP_RECOVER(); \
    while (!EP_FP_READY()) { \
        if (!(ticks)) { expired; } \
        --(ticks); Delay_us(50); EP_FP_RECOVER(); \
    } \
} while (0)

/* XC8 internal depth 0. */
static unsigned char ep_fp_read_byte(unsigned char *value, unsigned int ticks) {
    EP_FP_WAIT(ticks, return 0);
    *value = EP_FP_READ();
    return 1;
}

/* XC8 internal depth 0. */
static unsigned char ep_fp_get_reply(unsigned int first_ticks) {
    unsigned char pos = 0, payload = 0, octet;
    unsigned int sum = 0, ticks;
    ep_fp_state.received = 0;
    for (;;) {
        ticks = pos ? FP_T_BYTE : first_ticks;
        EP_FP_WAIT(ticks, return FP_TIMEOUT);
        octet = EP_FP_READ();
        if (!pos && octet != 0xef) {
            if (!ticks) return FP_TIMEOUT;
            first_ticks = ticks - 1u;
            continue;
        }
        switch (pos) {
        case 0: break;
        case 1: if (octet != 1) return FP_BAD_REPLY; break;
        case 2: if (octet != EP_FP_ADDRESS0) return FP_BAD_REPLY; break;
        case 3: if (octet != EP_FP_ADDRESS1) return FP_BAD_REPLY; break;
        case 4: if (octet != EP_FP_ADDRESS2) return FP_BAD_REPLY; break;
        case 5: if (octet != EP_FP_ADDRESS3) return FP_BAD_REPLY; break;
        case 6: if (octet != 7) return FP_BAD_REPLY; sum = 7; break;
        case 7: if (octet) return FP_BAD_REPLY; break;
        case 8:
            if (octet < 3 || octet > sizeof(ep_fp_state.reply) + 2u) return FP_BAD_REPLY;
            payload = octet - 2u; sum += octet; break;
        default:
            if (pos < 9u + payload) {
                ep_fp_state.reply[pos - 9u] = octet; sum += octet;
            } else if (pos == 9u + payload) {
                if (octet != (unsigned char)(sum >> 8)) return FP_BAD_REPLY;
            } else {
                if (octet != (unsigned char)sum) return FP_BAD_REPLY;
                ep_fp_state.received = payload;
                return ep_fp_state.reply[0];
            }
        }
        ++pos;
    }
}

/* The comma expression sequences the three wire operations at the caller's depth. */
#define EP_FP_COMMAND(n) (ep_fp_flush(), ep_fp_send(n), ep_fp_get_reply(FP_T_REPLY))
static unsigned char ep_fp_command(unsigned char n) {
    if (!n || n > sizeof(ep_fp_state.command)) return FP_BAD_REPLY;
    return EP_FP_COMMAND(n);
}

/* Common packet layout for the supported instructions. */
static unsigned char ep_fp_exec(unsigned char op, unsigned char buffer, unsigned int id) {
    unsigned char n = 1;
    ep_fp_state.command[0] = op;
    switch (op) {
    case 0x13:
        ep_fp_state.command[1] = (unsigned char)((unsigned long)FP_PASSWORD >> 24);
        ep_fp_state.command[2] = (unsigned char)((unsigned long)FP_PASSWORD >> 16);
        ep_fp_state.command[3] = (unsigned char)((unsigned long)FP_PASSWORD >> 8);
        ep_fp_state.command[4] = (unsigned char)FP_PASSWORD; n = 5; break;
    case 0x02: ep_fp_state.command[1] = buffer; n = 2; break;
    case 0x04:
        ep_fp_state.command[1] = buffer; ep_fp_state.command[2] = 0; ep_fp_state.command[3] = 0;
        ep_fp_state.command[4] = (unsigned char)(FP_LIB_SIZE >> 8);
        ep_fp_state.command[5] = (unsigned char)FP_LIB_SIZE; n = 6; break;
    case 0x06:
        ep_fp_state.command[1] = buffer; ep_fp_state.command[2] = (unsigned char)(id >> 8);
        ep_fp_state.command[3] = (unsigned char)id; n = 4; break;
    case 0x0c:
        ep_fp_state.command[1] = (unsigned char)(id >> 8); ep_fp_state.command[2] = (unsigned char)id;
        ep_fp_state.command[3] = 0; ep_fp_state.command[4] = 1; n = 5; break;
    }
    return EP_FP_COMMAND(n);
}

/* Internal variants deliberately share a caller frame for the high-level workflows. */
#define EP_FP_WORD(i) (((unsigned int)ep_fp_state.reply[i] << 8) | ep_fp_state.reply[(i) + 1])
static unsigned char ep_fp_search(unsigned char buffer, unsigned int *id) {
    unsigned char r = ep_fp_exec(4, buffer, 0);
    if (r == FP_OK) {
        if (ep_fp_state.received != 5) return FP_BAD_REPLY;
        *id = EP_FP_WORD(1); ep_fp_state.score = EP_FP_WORD(3);
    }
    return r;
}
static unsigned char ep_fp_count(unsigned int *count) {
    unsigned char r = ep_fp_exec(0x1d, 0, 0);
    if (r == FP_OK) {
        if (ep_fp_state.received != 3) return FP_BAD_REPLY;
        *count = EP_FP_WORD(1);
    }
    return r;
}
static unsigned char ep_fp_init(void) {
    unsigned char i, r;
    ep_fp_state.score = 0;
    Delay_ms(500);
    for (i = 0; i < 3; ++i) {
        r = ep_fp_exec(0x13, 0, 0);
        if (r == FP_OK) break;
        Delay_ms(200);
    }
    return r;
}
static unsigned char ep_fp_identify(unsigned int *id) {
    unsigned char r = ep_fp_exec(1, 0, 0);
    if (r == FP_OK) r = ep_fp_exec(2, 1, 0);
    if (r == FP_OK) r = ep_fp_search(1, id);
    return r;
}
static unsigned char ep_fp_touch(unsigned char buffer) {
    /* Buffer zero waits for release. Buffers one/two capture features. */
    unsigned char i, r;
    for (i = 0; i < (unsigned char)FP_TRIES; ++i) {
        r = ep_fp_exec(1, 0, 0);
        if (!buffer && r == FP_NO_FINGER) return FP_OK;
        if (buffer && r == FP_OK) return ep_fp_exec(2, buffer, 0);
        if (r != (buffer ? FP_NO_FINGER : FP_OK)) return r;
        Delay_ms(200);
    }
    return buffer ? FP_NO_FINGER : FP_TIMEOUT;
}
static unsigned char ep_fp_save(unsigned int id) {
    unsigned char r;
    if (id >= FP_LIB_SIZE) return FP_BAD_ID;
    r = ep_fp_exec(5, 0, 0);
    return r == FP_OK ? ep_fp_exec(6, 1, id) : r;
}
static unsigned char ep_fp_enroll(unsigned int id) {
    unsigned char r;
    if (id >= FP_LIB_SIZE) return FP_BAD_ID;
    r = ep_fp_touch(1);
    if (r == FP_OK) r = ep_fp_touch(0);
    if (r == FP_OK) r = ep_fp_touch(2);
    if (r == FP_OK) r = ep_fp_save(id);
    return r;
}


static unsigned char ep_fp_store(unsigned char buffer, unsigned int id) {
    if (id >= FP_LIB_SIZE) return FP_BAD_ID;
    return ep_fp_exec(6, buffer, id);
}
static unsigned char ep_fp_delete(unsigned int id) {
    if (id >= FP_LIB_SIZE) return FP_BAD_ID;
    return ep_fp_exec(0x0c, 0, id);
}
static unsigned char ep_fp_capture(unsigned char buffer) {
    if (buffer != 1 && buffer != 2) return FP_BAD_REPLY;
    return ep_fp_touch(buffer);
}

#define EP_FP_RESOURCES EP_UART_RESOURCES; EP_CLAIM(uart1_protocol, ep_r307); EP_CLAIM(uart1_rx_protocol, ep_r307)
#define EP_FP_PUBLIC(call) EP_CHECKED((ep_fp_reserve(), (call)), EP_FP_RESOURCES)
#define fp_cmd   (*((ep_fp_reserve(), &ep_fp_state.command)))
#define fp_reply (*((ep_fp_reserve(), &ep_fp_state.reply)))
#define fp_score (*((ep_fp_reserve(), &ep_fp_state.score)))
/* XC8 internal depth 0. */
#define fp_send(n) \
    EP_FP_PUBLIC(ep_fp_send(n))
/* XC8 internal depth 0. */
#define fp_flush() \
    EP_FP_PUBLIC(ep_fp_flush())
/* XC8 internal depth 0. */
#define fp_read_byte(value, ticks) \
    EP_FP_PUBLIC(ep_fp_read_byte(value, ticks))
/* XC8 internal depth 0. */
#define fp_get_reply(ticks) \
    EP_FP_PUBLIC(ep_fp_get_reply(ticks))
/* XC8 internal depth 1. */
#define fp_command(n) \
    EP_FP_PUBLIC(ep_fp_command(n))
/* XC8 internal depth 1. */
#define fp_verify_password() \
    EP_FP_PUBLIC(ep_fp_exec(0x13, 0, 0))
/* XC8 internal depth 1. */
#define fp_gen_img() \
    EP_FP_PUBLIC(ep_fp_exec(1, 0, 0))
/* XC8 internal depth 1. */
#define fp_img2tz(buffer) \
    EP_FP_PUBLIC(ep_fp_exec(2, buffer, 0))
/* XC8 internal depth 1. */
#define fp_reg_model() \
    EP_FP_PUBLIC(ep_fp_exec(5, 0, 0))
/* XC8 internal depth 2. */
#define fp_store(buffer, id) \
    EP_FP_PUBLIC(ep_fp_store(buffer, id))
/* XC8 internal depth 2. */
#define fp_search_lib(buffer, id) \
    EP_FP_PUBLIC(ep_fp_search(buffer, id))
/* XC8 internal depth 2. */
#define fp_init() \
    EP_CHECKED((ep_fp_reserve(), (ep_uart1_init(EP_UART_SPBRG(57600), EP_UART_HIGH(57600)), ep_fp_init())), EP_FP_RESOURCES; \
        EP_STATIC_CHECK(EP_UART_OK(57600), baud_rate_error_over_2_percent))
/* XC8 internal depth 3. */
#define fp_identify(id) \
    EP_FP_PUBLIC(ep_fp_identify(id))
/* XC8 internal depth 3. */
#define fp_capture(buffer) \
    EP_FP_PUBLIC(ep_fp_capture(buffer))
/* XC8 internal depth 2. */
#define fp_wait_remove() \
    EP_FP_PUBLIC(ep_fp_touch(0))
/* XC8 internal depth 2. */
#define fp_save(id) \
    EP_FP_PUBLIC(ep_fp_save(id))
/* XC8 internal depth 3. */
#define fp_enroll(id) \
    EP_FP_PUBLIC(ep_fp_enroll(id))
/* XC8 internal depth 2. */
#define fp_delete(id) \
    EP_FP_PUBLIC(ep_fp_delete(id))
/* XC8 internal depth 1. */
#define fp_delete_all() \
    EP_FP_PUBLIC(ep_fp_exec(0x0d, 0, 0))
/* XC8 internal depth 2. */
#define fp_count(count) \
    EP_FP_PUBLIC(ep_fp_count(count))
#endif
