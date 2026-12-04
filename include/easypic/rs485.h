/* Addressed half-duplex RS-485 frames over UART1. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_RS485_H
#define EASYPIC_RS485_H
#if defined(RS485_rxtx_pin) != defined(RS485_rxtx_pin_direction)
#error "EasyPIC RS485: define the direction-control pin and its TRIS together"
#elif !defined(RS485_rxtx_pin)
#define RS485_rxtx_pin EP_PORTD.F2
#define RS485_rxtx_pin_direction EP_TRISD.F2
#endif
#define EP_RS_RESOURCES EP_UART_RESOURCES; EP_CLAIM(uart1_protocol, ep_rs_dir); EP_CLAIM(uart1_rx_protocol, ep_rs_dir); EP_PIN_CLAIM(RS485_rxtx_pin, ep_rs_dir)
#define EP_RS_START 0x96u
#define EP_RS_STOP  0xa9u
#define EP_RS_ESC   0x7du
static unsigned char ep_rs_address, ep_rs_active, ep_rs_escaped, ep_rs_count;
static unsigned char ep_rs_body[6];

static unsigned char ep_rs_crc(unsigned char crc, unsigned char byte) {
    crc ^= byte;
    for (unsigned char i = 0; i < 8u; ++i) {
        unsigned char top = crc & 0x80u;
        crc <<= 1;
        if (top) crc ^= 7u;
    }
    return crc;
}
static void ep_rs_emit(unsigned char byte) {
    if (byte == EP_RS_START || byte == EP_RS_STOP || byte == EP_RS_ESC) {
        (UART1_Write)((char)EP_RS_ESC);
        byte ^= 0x20u;
    }
    (UART1_Write)((char)byte);
}

/* Internal call depth 2, including the UART write beneath byte escaping. */
static void ep_rs_send(const void *payload, unsigned char count, unsigned char address, unsigned char reply) {
    const unsigned char *data = (const unsigned char *)payload;
    if (count > 3u) return;
    unsigned char header = count | reply;
    unsigned char crc = ep_rs_crc(0, address);
    RS485_rxtx_pin = 1;
    Delay_us(1);
    (UART1_Write)((char)EP_RS_START);
    ep_rs_emit(address);
    ep_rs_emit(header);
    crc = ep_rs_crc(crc, header);
    for (unsigned char i = 0; i < count; ++i) {
        unsigned char byte = data[i];
        ep_rs_emit(byte);
        crc = ep_rs_crc(crc, byte);
    }
    ep_rs_emit(crc);
    (UART1_Write)((char)EP_RS_STOP);
    while (!EP_PIR1.F4 || !(UART1_Tx_Idle)()) { }
    RS485_rxtx_pin = 0;
}

/* Internal call depth 0. UART1_Init supplies the application's baud rate. */
static void ep_rs_init(unsigned char address) {
    RS485_rxtx_pin = 0;
    RS485_rxtx_pin_direction = 0;
    ep_rs_address = address;
    ep_rs_active = ep_rs_count = ep_rs_escaped = 0;
}

static void ep_rs_accept(unsigned char *out, unsigned char master) {
    unsigned char n = ep_rs_count;
    if (n < 3u || ep_rs_escaped) { out[5] = 255u; return; }
    unsigned char address = ep_rs_body[0], header = ep_rs_body[1];
    unsigned char length = header & 3u;
    if ((header & 0x7cu) || n != length + 3u) { out[5] = 255u; return; }
    if (((header & 0x80u) != 0) != master) return;
    if (!master && address != ep_rs_address &&
        !(address == 50u && ep_rs_address != EP_RS_START && ep_rs_address != EP_RS_STOP)) return;
    unsigned char crc = 0;
    for (unsigned char i = 0; i < n; ++i) crc = ep_rs_crc(crc, ep_rs_body[i]);
    if (crc) { out[5] = 255u; return; }
    for (unsigned char i = 0; i < length; ++i) out[i] = ep_rs_body[i+2u];
    out[3] = length;
    if (master) out[6] = address;
    out[4] = 255u;
}

/* Internal call depth 2 through frame validation and the CRC. One byte per poll. */
static void ep_rs_receive(void *buffer, unsigned char master) {
    unsigned char *out = (unsigned char *)buffer;
    if (!(UART1_Data_Ready)()) return;
    unsigned char byte = (unsigned char)(UART1_Read)();
    if (byte == EP_RS_START) {
        ep_rs_active = 1;
        ep_rs_count = ep_rs_escaped = 0;
    } else if (ep_rs_active) {
        if (byte == EP_RS_STOP) {
            ep_rs_accept(out, master);
            ep_rs_active = 0;
        } else if (!ep_rs_escaped && byte == EP_RS_ESC) {
            ep_rs_escaped = 1;
        } else if (ep_rs_count < sizeof ep_rs_body) {
            ep_rs_body[ep_rs_count++] = ep_rs_escaped ? byte ^ 0x20u : byte;
            ep_rs_escaped = 0;
        } else {
            ep_rs_active = 0;
            out[5] = 255u;
        }
    }
}
/* Master/Slave Init: 0 internal calls. */
#define RS485Master_Init() EP_CHECKED(ep_rs_init(0), EP_RS_RESOURCES)
#define RS485Slave_Init(addr) EP_CHECKED(ep_rs_init(addr), EP_RS_RESOURCES)
/* Master/Slave Send: 2 internal calls. */
#define RS485Master_Send(data,n,addr) EP_CHECKED(ep_rs_send(data,n,addr,0), EP_RS_RESOURCES)
#define RS485Slave_Send(data,n) EP_CHECKED(ep_rs_send(data,n,ep_rs_address,0x80u), EP_RS_RESOURCES)
/* Master/Slave Receive: 2 internal calls. */
#define RS485Master_Receive(out) EP_CHECKED(ep_rs_receive(out,1), EP_RS_RESOURCES)
#define RS485Slave_Receive(out) EP_CHECKED(ep_rs_receive(out,0), EP_RS_RESOURCES)
#endif
