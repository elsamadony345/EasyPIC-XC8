/* Compile test: LCD on PORTD, single-transistor motor, no default config. */
#define _XTAL_FREQ 4000000UL
#define EASYPIC_NO_CONFIG
#pragma config FOSC = XT, WDTE = OFF, PWRTE = ON, BOREN = OFF, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF
#define LCD_RS RD0_bit
#define LCD_EN RD1_bit
#define LCD_D4 RD4_bit
#define LCD_D5 RD5_bit
#define LCD_D6 RD6_bit
#define LCD_D7 RD7_bit
#define LCD_RS_Direction TRISD0_bit
#define LCD_EN_Direction TRISD1_bit
#define LCD_D4_Direction TRISD4_bit
#define LCD_D5_Direction TRISD5_bit
#define LCD_D6_Direction TRISD6_bit
#define LCD_D7_Direction TRISD7_bit
#define LCD_COLUMNS 20
#define MOTOR1_DRIVER MOTOR_DRIVER_SINGLE
#define MOTOR_PWM_FREQ 1000
#include "EasyPIC.h"
void main(void) {
    Lcd_Init(); Lcd_Out(4, 20, "!"); Motor_Init(); Motor1_Forward(100); Motor1_Set(-5);
    UART1_Init(9600);
    while (1) { }
}
