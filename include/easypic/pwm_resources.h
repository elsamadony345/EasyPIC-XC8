/* Public PWM calls share Timer2, but both channels must agree on its period.
 * Comparing bits in two sets of declarations allows a single-channel application
 * to retune freely. A declaration conflicts only with an opposite bit claimed by
 * the other channel. No objects are allocated. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_PWM_RESOURCES_H
#define EASYPIC_PWM_RESOURCES_H

#define EP_PWM_BIT_CLAIMS(channel, period, bit) \
    EP_CLAIM_IF(pwm_frequency_##bit##_a, channel, (((period) >> bit) & 1u) == (channel - 1)); \
    EP_CLAIM_IF(pwm_frequency_##bit##_b, channel, (((period) >> bit) & 1u) != (channel - 1))

#define EP_PWM_CLAIMS_1 EP_CLAIM(timer2, ep_pwm); EP_CLAIM(pin_RC2, ep_pwm)
#define EP_PWM_CLAIMS_2 EP_CLAIM(timer2, ep_pwm); EP_CLAIM(pin_RC1, ep_pwm)
#define EP_PWM_CHANNEL_INIT(channel, freq) do { \
    EP_PWM_CLAIMS_##channel; \
    enum { ep_period = (EP_PWM_PR2(freq, EP_PWM_PRE(freq)) + 1u) * EP_PWM_PRE(freq) - 1u }; \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 0); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 1); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 2); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 3); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 4); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 5); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 6); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 7); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 8); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 9); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 10); \
    EP_PWM_BIT_CLAIMS(channel, ep_period, 11); \
    EP_PWM_INIT(freq); \
} while (0)
/* Each channel initializer makes one leaf call to set Timer2. */
#define PWM1_Init(freq) EP_PWM_CHANNEL_INIT(1, freq)
#define PWM2_Init(freq) EP_PWM_CHANNEL_INIT(2, freq)
#define PWM1_Set_Duty(duty) EP_CHECKED((PWM1_Set_Duty)(duty), EP_PWM_CLAIMS_1)
#define PWM1_Start() EP_CHECKED((PWM1_Start)(), EP_PWM_CLAIMS_1)
#define PWM1_Stop() EP_CHECKED((PWM1_Stop)(), EP_PWM_CLAIMS_1)
#define PWM2_Set_Duty(duty) EP_CHECKED((PWM2_Set_Duty)(duty), EP_PWM_CLAIMS_2)
#define PWM2_Start() EP_CHECKED((PWM2_Start)(), EP_PWM_CLAIMS_2)
#define PWM2_Stop() EP_CHECKED((PWM2_Stop)(), EP_PWM_CLAIMS_2)
#endif
