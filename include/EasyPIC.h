/*
 * EasyPIC-XC8 - mikroC-style API for Microchip XC8 (PIC16F877A).
 * SPDX-License-Identifier: MIT    https://github.com/<you>/EasyPIC-XC8
 *
 * Minimal program:
 *
 *     #define _XTAL_FREQ 20000000UL      // your clock, in Hz (required)
 *     #include "EasyPIC.h"
 *
 *     void main(void) {
 *         TRISB1_bit = 0;                 // RB1 = output
 *         while (1) {
 *             RB1_bit = 1;  Delay_ms(200);
 *             RB1_bit = 0;  Delay_ms(200);
 *         }
 *     }
 *
 * Options - #define them BEFORE including this file:
 *   EASYPIC_NO_CONFIG     you write your own #pragma config (otherwise safe defaults are set:
 *                         HS/XT oscillator from _XTAL_FREQ, watchdog OFF, LVP OFF, PWRT ON)
 *   EASYPIC_CORE_ONLY      include individual module headers after the device, delay and GPIO core
 *   EASYPIC_DOT_SYNTAX    exact mikroC dot syntax: PORTB.F1 = 1; whole byte = PORTB.value
 *   LCD_RS, LCD_EN, ...   LCD pins (see easypic/lcd.h)      MOTOR1_..., MOTOR2_... (motor.h)
 *   SOFT_UART_TX, ...     software UART pins and baud (easypic/soft_uart.h)
 *
 * Header-only: there are no .c files to add to your MPLAB X project. Functions are
 * `static`, so anything you do not call is not compiled into your program.
 * Use the library from ONE .c file (the one with main) - see docs/getting-started.md.
 */
#ifndef EASYPIC_H
#define EASYPIC_H

#define EASYPIC_VERSION_MAJOR 0
#define EASYPIC_VERSION_MINOR 6
#define EASYPIC_VERSION_PATCH 0
#define EASYPIC_VERSION_STRING "0.6.0"

#ifndef _XTAL_FREQ
#error "EasyPIC: add  #define _XTAL_FREQ 20000000UL  (your oscillator in Hz) above #include \"EasyPIC.h\""
#endif

#include <xc.h>

#if !defined(_16F877A) && !defined(__16F877A)
#error "EasyPIC-XC8 currently supports PIC16F877A only (MPLAB X: Project Properties > Device). Note: PIC16F877 (no A) is not supported."
#endif

/* XC8 prints warning (520) "function ... is never called" for every library function
 * your program does not use (they are removed from the program anyway). We silence it here.
 * Note (tested, XC8 v4.00): the code generator applies this to the WHOLE file, so your own
 * unused functions will not be reported either. Define EASYPIC_SHOW_UNUSED_WARNINGS before
 * the include to see all of them again. See docs/adr/0001-register-syntax.md. */
#ifndef EASYPIC_SHOW_UNUSED_WARNINGS
#pragma warning push
#pragma warning disable 520
#endif

#include "easypic/types.h"
#include "devices/pic16f877a.h"
#include "easypic/resources.h"
#include "easypic/config.h"
#include "easypic/delay.h"
#include "easypic/gpio.h"
#ifndef EASYPIC_CORE_ONLY
#include "easypic/conversions.h"
#include "easypic/sprint.h"
#include "easypic/stdlib.h"
#include "easypic/trigonometry.h"
#include "easypic/time.h"
#include "easypic/sound.h"
#include "easypic/keypad.h"
#include "easypic/lcd.h"
#include "easypic/uart.h"
#include "easypic/adc.h"
#include "easypic/pwm.h"
#include "easypic/motor.h"
#include "easypic/pwm_resources.h"
#include "easypic/eeprom.h"
#include "easypic/spi.h"
#include "easypic/i2c.h"
#include "easypic/soft_i2c.h"
#include "easypic/soft_spi.h"
#include "easypic/onewire.h"
#include "easypic/manchester.h"
#include "easypic/ps2.h"
#include "easypic/rs485.h"
#include "easypic/flash.h"
#include "easypic/expander.h"
#include "easypic/glcd.h"
#include "easypic/t6963c.h"
#include "easypic/s1d13700.h"
#include "easypic/spi_lcd.h"
#include "easypic/spi_lcd8.h"
#include "easypic/spi_glcd.h"
#include "easypic/spi_t6963c.h"
#include "easypic/touch_panel.h"
#include "easypic/canspi.h"
#include "easypic/mmc.h"
#include "easypic/memory_manager.h"
#include "easypic/printout.h"
#include "easypic/builtins.h"
#include "easypic/soft_uart.h"
#include "easypic/rc522.h"
#include "easypic/r307.h"
#include "easypic/hcsr04.h"
#include "easypic/servo.h"
#include "easypic/dfplayer.h"
#include "easypic/at24c.h"
#include "easypic/link.h"
#endif

#ifndef EASYPIC_SHOW_UNUSED_WARNINGS
#pragma warning pop
#endif

#endif /* EASYPIC_H */
