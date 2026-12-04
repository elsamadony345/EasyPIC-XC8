/* Compile test: every public function/macro of the default mode is used at least once. */
#define _XTAL_FREQ 20000000UL
#define MOTOR_USE_MOTOR2
#include "EasyPIC.h"
volatile unsigned char sink;
const unsigned char smiley[8] = {0, 10, 10, 0, 17, 14, 0, 0};
void main(void) {
    char t[12]; unsigned int v; unsigned char i = 3;
    EasyPIC_AllDigital();
    TRISB = 0; PORTB = 0xFF; PORTB <<= 1; PORTB >>= 1; PORTB = (unsigned char)(1u << i);
    RB1_bit = 1; TRISB1_bit = 0; PORTB_F2 = 1; TRISB_F2 = 0; PORTD_B3 = 1; sink = PORTB_F7;
    INTCON_F7 = 0; ADCON1_F7 = 1;
    Delay_ms(10); Delay_us(10); Delay_Cyc(3); Vdelay_ms(v = (unsigned int)PORTA);
    Delay_1us(); Delay_10us(); Delay_22us(); Delay_50us(); Delay_80us(); Delay_500us();
    Delay_5500us(); Delay_1ms(); Delay_5ms(); Delay_8ms(); Delay_10ms(); Delay_100ms(); Delay_1sec();
    sink = Button(&PORTB, 0, 10, 0);
    ByteToStr(200, t); ShortToStr(-5, t); WordToStr(60000u, t); IntToStr(-32768, t);
    LongToStr(-2000000000L, t); LongWordToStr(4000000000UL, t); Ltrim(t);
    sink = Dec2Bcd(59); sink = Bcd2Dec(0x59);
    Lcd_Init(); Lcd_Cmd(_LCD_CLEAR); Lcd_Out(1, 1, "Hi"); Lcd_Out(2, 3, t); Lcd_Out_Cp("x");
    Lcd_Chr(1, 16, 'A'); Lcd_Chr_Cp('B'); Lcd_Custom_Char(0, smiley);
    UART1_Init(9600); UART1_Write('A'); UART1_Write_Text("ok"); UART1_Write_Text(t);
    if (UART1_Data_Ready()) { sink = (unsigned char)UART1_Read(); }
    sink = UART1_Tx_Idle();
    ADC_Init(); ADC_Init_Advanced(_ADC_AN0_ONLY); v = ADC_Read(0);
    PWM1_Init(5000); PWM1_Set_Duty(128); PWM1_Start(); PWM2_Set_Duty(10); PWM2_Start(); PWM1_Stop(); PWM2_Stop();
    Motor_Init(); Motor1_Forward(50); Motor1_Reverse(50); Motor1_Brake(); Motor1_Set(-20); Motor1_Stop();
    Motor2_Forward(10); Motor2_Reverse(10); Motor2_Brake(); Motor2_Set(30); Motor2_Stop();
    while (1) { }
}
