/* Fixed-clock PIC16 built-in equivalents. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_BUILTINS_H
#define EASYPIC_BUILTINS_H
/* Lvalue byte views preserve access to volatile PIC registers and objects. */
#define Lo(v)      (((volatile unsigned char *)&(v))[0])
#define Hi(v)      (((volatile unsigned char *)&(v))[1])
#define Higher(v)  (((volatile unsigned char *)&(v))[2])
#define Highest(v) (((volatile unsigned char *)&(v))[3])
#define LoWord(v) ((uint16_t)(v))
#define HiWord(v) ((uint16_t)((uint32_t)(v)>>16))
/* Internal depth zero for byte/word and compile-time frequency conversions. */
static unsigned char ep_swap_nibbles(unsigned char byte) {
    return (unsigned char)((byte<<4) | (byte>>4));
}
#define Swap(b) ep_swap_nibbles(b)
#define swap(b) ep_swap_nibbles(b)
#define Clock_kHz() ((unsigned int)((_XTAL_FREQ+500UL)/1000UL))
#define Clock_MHz() ((unsigned char)((_XTAL_FREQ+500000UL)/1000000UL))
#define Get_Fosc_kHz() ((unsigned long)Clock_kHz())
/* Convert the requested duration at the supplied clock into nominal delay
 * units. Integer scaling reaches one compiler arithmetic call. */
static void VDelay_Advanced_ms(unsigned int ms,unsigned int clock_khz) {
    if (!clock_khz || !ms) return;
    if (clock_khz == Clock_kHz()) { Vdelay_ms(ms); return; }
    unsigned long product=(unsigned long)ms*clock_khz;
    unsigned long nominal_ms=product / Clock_kHz();
    unsigned int fraction=(unsigned int)(product % Clock_kHz());
    while (nominal_ms) { Delay_ms(1); --nominal_ms; }
    unsigned int us=(unsigned int)((unsigned long)fraction*1000u/Clock_kHz());
    while (us>=100u) {Delay_us(100); us-=100u;}
    while (us>=10u) {Delay_us(10); us-=10u;}
}
#define Vdelay_Advanced_ms VDelay_Advanced_ms
#endif
