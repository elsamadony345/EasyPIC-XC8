/* EasyPIC-XC8: hardware PWM on CCP1 (RC2) and CCP2 (RC1).
 * SPDX-License-Identifier: MIT
 *
 *     PWM1_Init(5000);        // Hz, constant (computed at compile time, like mikroC)
 *     PWM1_Set_Duty(128);     // 0..255  (0 = always low, 255 = always high*)
 *     PWM1_Start();
 *     PWM1_Stop();            // module off AND pin driven low (safe for motors)
 *
 * Both channels share Timer2, so PWM1 and PWM2 always run at the same frequency:
 * both initializers must select the same period. Range at 20 MHz: 1221 Hz .. 2.5 MHz (resolution
 * drops at high frequency). Out-of-range frequencies are a compile error.
 * *255 is 100 % unless PR2 = 255 (only for the lowest frequency of each prescaler),
 *  where it is 1023/1024.                                                            */
#ifndef EASYPIC_PWM_H
#define EASYPIC_PWM_H

#define EP_PWM_PR2(f, pre)  ((((_XTAL_FREQ) / (4UL * (pre))) + (unsigned long)(f) / 2UL) / (unsigned long)(f) - 1UL)
#define EP_PWM_PRE(f)       (EP_PWM_PR2(f, 1UL) <= 255UL ? 1UL : (EP_PWM_PR2(f, 4UL) <= 255UL ? 4UL : 16UL))
#define EP_PWM_CKPS(f)      (EP_PWM_PRE(f) == 1UL ? 0u : (EP_PWM_PRE(f) == 4UL ? 1u : 2u))
/* Timer2 can represent 2..256 counts with prescalers 1, 4 or 16. */
#define EP_PWM_FREQ_OK(f)   ((unsigned long)(f) >= ((_XTAL_FREQ) + 16383UL) / 16384UL && \
                             (unsigned long)(f) <= (_XTAL_FREQ) / 8UL)

static unsigned char ep_pwm_pr2 = 255;

static void ep_pwm_timer2_init(unsigned char pr2, unsigned char ckps) {
    ep_pwm_pr2 = pr2;
    EP_PR2.value = pr2;
    EP_T2CON.value = (unsigned char)((EP_T2CON.value & 0x04u) | ckps); /* keep TMR2ON, set prescaler */
}

/* The values are folded into enum constants first, so no constant comparison is left in
 * the generated code (XC8 warns (768)/(759) about those). */
#define EP_PWM_INIT(freq_hz) do { \
        EP_STATIC_CHECK(EP_PWM_FREQ_OK(freq_hz), pwm_frequency_out_of_range); \
        enum { ep_pwm_pr2_c = (int)EP_PWM_PR2(freq_hz, EP_PWM_PRE(freq_hz)), \
               ep_pwm_ckps_c = (int)EP_PWM_CKPS(freq_hz) }; \
        ep_pwm_timer2_init((unsigned char)ep_pwm_pr2_c, (unsigned char)ep_pwm_ckps_c); } while (0)


/* duty 0..255 -> 10-bit compare value for the current period */
static unsigned int ep_pwm_duty10(unsigned char duty) {
    unsigned int period4 = (unsigned int)(((unsigned int)ep_pwm_pr2 + 1u) << 2);
    unsigned int d;
    if (duty == 255u) d = period4;
    else d = (unsigned int)(((unsigned int)duty * ((unsigned int)ep_pwm_pr2 + 1u)) >> 6);
    return d > 1023u ? 1023u : d;
}

/* Store a 10-bit compare value without spending another hardware stack slot. */
#define EP_PWM_STORE(channel, value10) do { \
    unsigned int ep_compare = (value10); \
    EP_CCPR##channel##L.value = (unsigned char)(ep_compare >> 2); \
    EP_CCP##channel##CON.value = (unsigned char)((EP_CCP##channel##CON.value & 0xCFu) \
                                     | ((ep_compare & 3u) << 4)); \
} while (0)

/* XC8 internal depth 2. */
static void PWM1_Set_Duty(unsigned char new_duty) {
    EP_PWM_STORE(1, ep_pwm_duty10(new_duty));
}

/* XC8 internal depth 2. */
static void PWM2_Set_Duty(unsigned char new_duty) {
    EP_PWM_STORE(2, ep_pwm_duty10(new_duty));
}

/* XC8 internal depth 0. */
static void PWM1_Start(void) {
    EP_TRISC.F2 = 0;
    EP_CCP1CON.value = (unsigned char)((EP_CCP1CON.value & 0x30u) | 0x0Cu);  /* PWM mode */
    EP_T2CON.F2 = 1;                                                         /* TMR2ON */
}
/* XC8 internal depth 0. */
static void PWM2_Start(void) {
    EP_TRISC.F1 = 0;
    EP_CCP2CON.value = (unsigned char)((EP_CCP2CON.value & 0x30u) | 0x0Cu);
    EP_T2CON.F2 = 1;
}

/* XC8 internal depth 0. */
static void PWM1_Stop(void) { EP_CCP1CON.value &= 0x30u; EP_PORTC.F2 = 0; }
/* XC8 internal depth 0. */
static void PWM2_Stop(void) { EP_CCP2CON.value &= 0x30u; EP_PORTC.F1 = 0; }

#endif
