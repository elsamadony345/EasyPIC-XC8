/* EasyPIC-XC8: configuration bits - the one place oscillator/watchdog are set.
 * SPDX-License-Identifier: MIT
 *
 * Why this exists: a project with no #pragma config leaves the config word erased
 * (all 1s) = watchdog ON and RC oscillator. In SimulIDE that shows up as endless
 * "McuWdt::runEvent - Watchdog Reset" and LEDs that never get past the first step.
 *
 * Defaults: oscillator chosen from _XTAL_FREQ (HS above 4 MHz, XT up to 4 MHz),
 * WDT off, power-up timer on, brown-out reset on, low-voltage programming off
 * (keeps RB3 usable as normal I/O), no code protection.
 * Write your own #pragma config instead by defining EASYPIC_NO_CONFIG first.  */
#ifndef EASYPIC_CONFIG_H
#define EASYPIC_CONFIG_H

#ifndef EASYPIC_NO_CONFIG
  #if _XTAL_FREQ > 20000000UL
    #error "EasyPIC: PIC16F877A maximum clock is 20 MHz"
  #elif _XTAL_FREQ > 4000000UL
    #pragma config FOSC = HS
  #elif _XTAL_FREQ > 200000UL
    #pragma config FOSC = XT
  #else
    #pragma config FOSC = LP
  #endif
  #pragma config WDTE = OFF
  #pragma config PWRTE = ON
  #pragma config BOREN = ON
  #pragma config LVP = OFF
  #pragma config CPD = OFF
  #pragma config WRT = OFF
  #pragma config CP = OFF
#endif

#endif
