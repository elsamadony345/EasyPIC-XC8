/* PIC16F877A hardware ownership. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_RESOURCES_H
#define EASYPIC_RESOURCES_H

/* Repeated extern declarations describe one resource in the translation unit.
 * Different owners have incompatible types. The declarations never define
 * objects, emit instructions, or take a return-stack slot. Keep them at public
 * call sites so merely including an unused driver does not reserve hardware. */
#define EP_CLAIM(resource, owner) extern char (*ep_conflict_##resource)[owner]
/* A null pointer constant can adopt the int-pointer operand's type. A
 * runtime expression cast to void* instead makes the conditional void*.
 * _Generic inspects that type without evaluating the user's expression. */
#define EP_IS_INTEGER_CONSTANT(value) \
    _Generic((1 ? (void *)((long)(value) * 0L) : (int *)0), int *: 1, default: 0)

/* An incomplete array type is compatible with every owner. Choosing it leaves
 * a resource free when the constant condition is false. */
#define EP_CLAIM_IF(resource, owner, condition) \
    extern __typeof__(__builtin_choose_expr((condition), (char (*)[owner])0, \
                                             (char (*)[])0)) ep_conflict_##resource
#define EP_CHECKED(call, ...) \
    ((void)sizeof(__typeof__(__extension__ ({ __VA_ARGS__; (char)0; }))), (call))

enum {
    ep_app = 1, ep_r307, ep_spi, ep_i2c, ep_pwm, ep_motor, ep_usart,
    ep_lcd_rs, ep_lcd_en, ep_lcd_d4, ep_lcd_d5, ep_lcd_d6, ep_lcd_d7, ep_lcd_rw,
    ep_soft_tx, ep_soft_rx, ep_motor_in1, ep_motor_in2, ep_motor2_in1, ep_motor2_in2, ep_si_scl, ep_si_sda, ep_sspi_clock, ep_sspi_in, ep_sspi_out, ep_man_tx, ep_man_rx, ep_ps2_data, ep_ps2_clock, ep_rs_dir, ep_exp_cs, ep_exp_rst, ep_glcd_data, ep_glcd_cs1, ep_glcd_cs2, ep_glcd_rs, ep_glcd_rw, ep_glcd_en, ep_glcd_rst, ep_tc_data, ep_tc_wr, ep_tc_rd, ep_tc_cd, ep_tc_rst, ep_s1_data, ep_s1_wr, ep_s1_rd, ep_s1_a0, ep_s1_res, ep_s1_cs, ep_tp_drive_a, ep_tp_drive_b, ep_tp_x, ep_tp_y, ep_can_cs, ep_can_reset, ep_sd_cs, ep_keypad, ep_rfid_cs, ep_rfid_reset,
    ep_sonar_trig1, ep_sonar_echo1, ep_sonar_trig2, ep_sonar_echo2,
    ep_sonar_trig3, ep_sonar_echo3, ep_sonar_trig4, ep_sonar_echo4, ep_servo1, ep_servo2, ep_dfplayer, ep_link
};

#ifdef EASYPIC_RESERVE_TIMER0
EP_CLAIM(timer0, ep_app);
#endif
#ifdef EASYPIC_RESERVE_TIMER1
EP_CLAIM(timer1, ep_app);
#endif
#ifdef EASYPIC_RESERVE_TIMER2
EP_CLAIM(timer2, ep_app);
#endif

/* The device table splits a supported register.member lvalue into a port
 * letter and bit number. All aliases for the same pin produce the same name. */
#define EP_PIN_NAME(port, dot, bit) pin_R##port##bit
#define EP_PIN_UNPACK(...) EP_PIN_NAME(__VA_ARGS__)
#define EP_PIN_PARSE(pin) EP_PIN_UNPACK(EP_PIN_HEAD_##pin##_EP_PIN_TAIL)
#define EP_PIN_CLAIM_(resource, owner) EP_CLAIM(resource, owner)
#define EP_PIN_CLAIM(pin, owner) EP_PIN_CLAIM_(EP_PIN_PARSE(pin), owner)

#define EP_SPI_RESOURCES \
    EP_CLAIM(mssp, ep_spi); EP_CLAIM(pin_RC3, ep_spi); \
    EP_CLAIM(pin_RC4, ep_spi); EP_CLAIM(pin_RC5, ep_spi)
#define EP_I2C_RESOURCES \
    EP_CLAIM(mssp, ep_i2c); EP_CLAIM(pin_RC3, ep_i2c); EP_CLAIM(pin_RC4, ep_i2c)
#define EP_UART_RESOURCES EP_CLAIM(pin_RC6, ep_usart); EP_CLAIM(pin_RC7, ep_usart)

#endif
