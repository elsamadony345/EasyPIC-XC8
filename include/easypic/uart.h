/* EasyPIC-XC8: hardware UART (USART, RC6 = TX, RC7 = RX), 8N1.
 * SPDX-License-Identifier: MIT
 *
 *     UART1_Init(9600);                    // baud must be a constant (like mikroC)
 *     UART1_Write_Text("Hello\r\n");
 *     if (UART1_Data_Ready()) { char c = UART1_Read(); UART1_Write(c); }
 *
 * UART1_Init computes SPBRG at compile time and refuses to compile when the closest
 * achievable baud rate is more than 2% off (e.g. 115200 at 20 MHz is 1.4% off: OK;
 * 115200 at 4 MHz is 8.5% off: compile error "EasyPIC_check_baud_rate_error_over_2_percent").
 * UART1_Write waits until the transmit buffer is free (at most one character time).
 * UART1_Read never waits: call it after UART1_Data_Ready() returned 1.
 * Receiver overrun (OERR) is cleared automatically by UART1_Data_Ready(); the byte that
 * caused it is lost - read often enough (one byte per ~1 ms at 9600 baud).          */
#ifndef EASYPIC_UART_H
#define EASYPIC_UART_H

#define EP_UART_BRGH_DIV(b)   (((_XTAL_FREQ) + 8UL * (unsigned long)(b)) / (16UL * (unsigned long)(b)))
#define EP_UART_BRGL_DIV(b)   (((_XTAL_FREQ) + 32UL * (unsigned long)(b)) / (64UL * (unsigned long)(b)))
#define EP_UART_HIGH(b)       (EP_UART_BRGH_DIV(b) <= 256UL)
#define EP_UART_SPBRG(b)      (EP_UART_HIGH(b) ? EP_UART_BRGH_DIV(b) - 1UL : EP_UART_BRGL_DIV(b) - 1UL)
#define EP_UART_ACTUAL(b)     (EP_UART_HIGH(b) ? (_XTAL_FREQ) / (16UL * (EP_UART_SPBRG(b) + 1UL)) \
                                               : (_XTAL_FREQ) / (64UL * (EP_UART_SPBRG(b) + 1UL)))
#define EP_UART_ABSDIFF(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))
#define EP_UART_OK(b)         (EP_UART_SPBRG(b) <= 255UL && \
                               EP_UART_ABSDIFF(EP_UART_ACTUAL(b), (unsigned long)(b)) * 50UL <= (unsigned long)(b))

static void ep_uart1_init(unsigned char spbrg, unsigned char brgh) {
    EP_TRISC.F6 = 1;              /* datasheet: both TRISC<7:6> set, SPEN takes the pins */
    EP_TRISC.F7 = 1;
    EP_SPBRG.value = spbrg;
    EP_TXSTA.value = brgh ? 0x24u : 0x20u;   /* TXEN, async, BRGH */
    EP_RCSTA.value = 0x90u;                  /* SPEN, CREN */
    (void)EP_RCREG.value;                    /* flush the 2-byte FIFO */
    (void)EP_RCREG.value;
}

/* XC8 macro expansion: one call to configure the USART. */
#define UART1_Init(baud_rate) do { \
        EP_UART_RESOURCES; \
        EP_STATIC_CHECK(EP_UART_OK(baud_rate), baud_rate_error_over_2_percent); \
        ep_uart1_init((unsigned char)EP_UART_SPBRG(baud_rate), (unsigned char)EP_UART_HIGH(baud_rate)); \
    } while (0)

/* XC8 internal call depth: 0. */
static unsigned char UART1_Data_Ready(void) {
    if (EP_RCSTA.F1) {           /* OERR: receiver stopped - restart it */
        EP_RCSTA.F4 = 0;         /* CREN = 0 */
        EP_RCSTA.F4 = 1;
    }
    return EP_PIR1.F5 ? 1u : 0u; /* RCIF */
}

/* XC8 internal call depth: 0. */
static char UART1_Read(void) {
    return (char)EP_RCREG.value; /* reading also clears FERR for this byte */
}

/* XC8 internal call depth: 0. */
static unsigned char UART1_Tx_Idle(void) {
    return EP_TXSTA.F1 ? 1u : 0u; /* TRMT: shift register empty */
}

/* XC8 internal call depth: 0. */
static void UART1_Write(char data_) {
    while (!EP_PIR1.F4) { }      /* TXIF: TXREG empty (always becomes 1 while TXEN = 1) */
    EP_TXREG.value = (unsigned char)data_;
}

/* XC8 internal call depth: 1. */
static void UART1_Write_Text(const char *uart_text) {
    while (*uart_text) UART1_Write(*uart_text++);
}

/* attempts counts received bytes; 255 waits until the marker arrives.
 * The caller provides room for the complete received string and trailing NUL.
 * Matching suffixes in caller storage handles overlapping markers without a FIFO.
 * XC8 internal call depth: 1. */
static void UART1_Read_Text(char *output, const char *delimiter, unsigned char attempts) {
    char *next = output;
    char *candidate = output;
    const char *marker_end = delimiter;
    *output = 0;
    if (!*delimiter) return;
    while (attempts) {
        char *scan;
        const char *marker;
        while (!UART1_Data_Ready()) { }
        *next++ = UART1_Read();
        *next = 0;
        if (*marker_end) ++marker_end;
        else ++candidate;
        if (!*marker_end) {
            scan = candidate;
            marker = delimiter;
            while (*marker && *scan == *marker) {
                ++scan;
                ++marker;
            }
            if (!*marker) return;
        }
        if (attempts != 255u) --attempts;
    }
}

#define UART1_Read_Text(out, delim, attempts) \
    EP_CHECKED((UART1_Read_Text)(out, delim, attempts), EP_UART_RESOURCES)
#define UART1_Write(ch) EP_CHECKED((UART1_Write)(ch), EP_UART_RESOURCES)
#define UART1_Read() EP_CHECKED((UART1_Read)(), EP_UART_RESOURCES)
#define UART1_Write_Text(text) EP_CHECKED((UART1_Write_Text)(text), EP_UART_RESOURCES)
#define UART1_Tx_Idle() EP_CHECKED((UART1_Tx_Idle)(), EP_UART_RESOURCES)
#define UART1_Data_Ready() EP_CHECKED((UART1_Data_Ready)(), EP_UART_RESOURCES)

/* This PIC has one hardware UART. */
#define UART_Read_Text UART1_Read_Text
#define UART_Data_Ready UART1_Data_Ready
#define UART_Tx_Idle UART1_Tx_Idle
#define UART_Read UART1_Read
#define UART_Write UART1_Write
#define UART_Write_Text UART1_Write_Text

#endif
