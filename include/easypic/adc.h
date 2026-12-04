/* EasyPIC-XC8: 10-bit ADC (AN0..AN7).
 * SPDX-License-Identifier: MIT
 *
 *     unsigned int v = ADC_Read(0);     // 0..1023, AN0 = RA0
 *
 * ADC_Read initialises the module on first use (right-justified result, conversion
 * clock picked from _XTAL_FREQ so TAD >= 1.6 us). It does NOT change which pins are
 * analog: after power-up all of AN0..AN7 are analog, so ADC_Read works out of the box.
 * If you called EasyPIC_AllDigital(), choose analog pins with ADC_Init_Advanced(pcfg):
 *     _ADC_ALL_ANALOG  AN0..AN7          _ADC_AN0_ONLY     AN0 only (RA1..RA5, RE0..2 digital)
 *     _ADC_AN0_AN1_AN3 AN0, AN1, AN3      _ADC_AN0_TO_AN4  AN0..AN4 (PORTE digital)
 * ADC_Read blocks for ~20 us acquisition + ~12 TAD conversion (about 40 us at 20 MHz). */
#ifndef EASYPIC_ADC_H
#define EASYPIC_ADC_H

#define _ADC_ALL_ANALOG   0x00u
#define _ADC_AN0_TO_AN4   0x02u
#define _ADC_AN0_AN1_AN3  0x04u
#define _ADC_AN0_ONLY     0x0Eu
#define _ADC_ALL_DIGITAL  0x06u

/* ADCS2 (ADCON1<6>) and ADCS1:0 (ADCON0<7:6>) - datasheet table 11-1 */
#if   _XTAL_FREQ <= 1250000UL
  #define EP_ADCS2 0u
  #define EP_ADCS10 0u
#elif _XTAL_FREQ <= 2500000UL
  #define EP_ADCS2 1u
  #define EP_ADCS10 0u
#elif _XTAL_FREQ <= 5000000UL
  #define EP_ADCS2 0u
  #define EP_ADCS10 1u
#elif _XTAL_FREQ <= 10000000UL
  #define EP_ADCS2 1u
  #define EP_ADCS10 1u
#else
  #define EP_ADCS2 0u
  #define EP_ADCS10 2u
#endif

/* XC8 internal call depth: 0. */
static void ADC_Init_Advanced(unsigned char pcfg) {
    EP_ADCON1.value = (unsigned char)(0x80u | (EP_ADCS2 << 6) | (pcfg & 0x0Fu)); /* ADFM = right */
    EP_ADCON0.value = (unsigned char)((EP_ADCS10 << 6) | 0x01u);                  /* ADON */
}

/* XC8 internal call depth: 1. */
static void ADC_Init(void) {
    ADC_Init_Advanced((unsigned char)(EP_ADCON1.value & 0x0Fu));   /* keep current PCFG */
}

/* Sample using the current converter and reference configuration.
 * XC8 internal call depth: 0. */
static unsigned int ADC_Get_Sample(unsigned char channel) {
    EP_ADCON0.value = (unsigned char)((EP_ADCON0.value & 0xC7u) | ((channel & 7u) << 3));
    Delay_us(20);                      /* acquisition time (datasheet: ~19.7 us) */
    EP_ADCON0.F2 = 1;                    /* GO */
    while (EP_ADCON0.F2) { }             /* hardware clears GO after ~12 TAD */
    return (unsigned int)(((unsigned int)EP_ADRESH.value << 8) | EP_ADRESL.value);
}

/* XC8 internal call depth: 2, including lazy initialization. */
static unsigned int ADC_Read(unsigned char channel) {
    if (!EP_ADCON0.F0) ADC_Init();
    return ADC_Get_Sample(channel);
}

#endif
