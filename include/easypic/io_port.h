/* Resolve a mikroC-style port argument to its direction register. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_IO_PORT_H
#define EASYPIC_IO_PORT_H

static volatile unsigned char *ep_pin_tris(volatile void *port, unsigned char pin) {
    if (pin >= 8u) return 0;
    if (port == &EP_PORTB) return &EP_TRISB.value;
    if (port == &EP_PORTC) return &EP_TRISC.value;
    if (port == &EP_PORTD) return &EP_TRISD.value;
    if (port == &EP_PORTA && pin < 6u) return &EP_TRISA.value;
    if (port == &EP_PORTE && pin < 3u) return &EP_TRISE.value;
    return 0;
}
#endif
