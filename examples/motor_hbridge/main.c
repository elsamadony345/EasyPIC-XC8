/* DC motor through an L298N / L293D H-bridge.              EasyPIC-XC8 example (MIT)
 * Wiring (L298N): ENA <- RC2 (remove the ENA jumper), IN1 <- RD0, IN2 <- RD1,
 *   OUT1/OUT2 -> motor, +12V/VS -> motor supply, GND shared with the PIC.
 * Sequence: ramp up forward, hold, brake, reverse at 60 %, coast, repeat.        */
#define _XTAL_FREQ 20000000UL
#define MOTOR1_DRIVER MOTOR_DRIVER_HBRIDGE
#include "EasyPIC.h"

void main(void) {
    unsigned char speed;
    Motor_Init();

    while (1) {
        for (speed = 0; speed <= 100; speed += 20) {   /* 0,20,..,100 % */
            Motor1_Forward(speed);
            Delay_ms(500);
        }
        Delay_ms(1000);
        Motor1_Brake();
        Delay_ms(500);
        Motor1_Reverse(60);
        Delay_ms(2000);
        Motor1_Stop();                                 /* coast */
        Delay_ms(1000);
    }
}
