/* Select a complete eight-bit PIC port at preprocessing time. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_PARALLEL8_H
#define EASYPIC_PARALLEL8_H
#define EP_PAR_JOIN_(a,b) a##b
#define EP_PAR_JOIN(a,b) EP_PAR_JOIN_(a,b)
#define EP_PAR_ID_PORTB 1
#define EP_PAR_ID_PORTC 2
#define EP_PAR_ID_PORTD 3
#define EP_PAR_ID_EP_PORTB 1
#define EP_PAR_ID_EP_PORTC 2
#define EP_PAR_ID_EP_PORTD 3
#define EP_PAR_BANK_1 B
#define EP_PAR_BANK_2 C
#define EP_PAR_BANK_3 D
#define EP_PAR_ID(port) EP_PAR_JOIN(EP_PAR_ID_,port)
#define EP_PAR_BANK(port) EP_PAR_JOIN(EP_PAR_BANK_,EP_PAR_ID(port))
#define EP_PAR_DATA(port) EP_PAR_JOIN(EP_PORT,EP_PAR_BANK(port))
#define EP_PAR_TRIS(port) EP_PAR_JOIN(EP_TRIS,EP_PAR_BANK(port))
#define EP_PAR_PINS_(bank,who) EP_CLAIM(pin_R##bank##0,who); EP_CLAIM(pin_R##bank##1,who); \
    EP_CLAIM(pin_R##bank##2,who); EP_CLAIM(pin_R##bank##3,who); EP_CLAIM(pin_R##bank##4,who); \
    EP_CLAIM(pin_R##bank##5,who); EP_CLAIM(pin_R##bank##6,who); EP_CLAIM(pin_R##bank##7,who)
#define EP_PAR_PINS(bank,who) EP_PAR_PINS_(bank,who)
#endif
