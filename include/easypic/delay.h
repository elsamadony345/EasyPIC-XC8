/* EasyPIC-XC8: delays (mikroC Delays library names).
 * SPDX-License-Identifier: MIT
 *
 *  Delay_ms(200);      constant only - exact, generated inline by XC8 (__delay_ms)
 *  Delay_us(50);       constant only
 *  Vdelay_ms(t);       variable allowed - loop of 1 ms steps (small loop overhead, see docs)
 *
 * Passing a variable to Delay_ms is a compile error, the same rule as mikroC.
 * Timing assumes _XTAL_FREQ matches the real (or simulated) clock exactly; if
 * SimulIDE's MCU clock is 4 MHz while _XTAL_FREQ says 20 MHz, every delay is 5x long. */
#ifndef EASYPIC_DELAY_H
#define EASYPIC_DELAY_H

#define Delay_ms(time_ms)   __delay_ms(time_ms)
#define Delay_us(time_us)   __delay_us(time_us)
/* mikroC: Delay_Cyc(n) waits n*10 instruction cycles */
#define Delay_Cyc(cycles_div_by_10) _delay((unsigned long)(cycles_div_by_10) * 10UL)

#define Delay_1us()     __delay_us(1)
#define Delay_10us()    __delay_us(10)
#define Delay_22us()    __delay_us(22)
#define Delay_50us()    __delay_us(50)
#define Delay_80us()    __delay_us(80)
#define Delay_500us()   __delay_us(500)
#define Delay_5500us()  __delay_us(5500)
#define Delay_1ms()     __delay_ms(1)
#define Delay_5ms()     __delay_ms(5)
#define Delay_8ms()     __delay_ms(8)
#define Delay_10ms()    __delay_ms(10)
#define Delay_100ms()   __delay_ms(100)
#define Delay_1sec()    __delay_ms(1000)

/* Runtime-length delay in milliseconds (0..65535). */
static void Vdelay_ms(unsigned int time_ms) {
    while (time_ms != 0u) {
        __delay_ms(1);
        time_ms--;
    }
}

#endif
