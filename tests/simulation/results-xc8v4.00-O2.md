| example | result | config word | evidence |
|---|---|---|---|
| blink_rb1 | PASS | 0x3f72 | RB1 toggles=11 in 2.4 s, every 200.001 ms (want 200.000 +-0.2%), off-tolerance=0, TRISB1 cleared=True |
| blink_rb1_dot | PASS | 0x3f72 | RB1 toggles=12 in 2.4 s, every 200.001 ms (want 200.000 +-0.2%), off-tolerance=0, TRISB1 cleared=True |
| led_chase | PASS | 0x3f72 | portb: 01 02 04 08 10 20 40 80 01 02 / step 1000.005 ms (want 1000) / all-zero seen=False / off-tolerance=0 |
| led_bounce | PASS | 0x3f72 | portb: 01 02 04 08 10 20 40 80 40 20 10 08 04 02 01 02 / step 1000.001 ms (want 1000) / all-zero seen=False / off-tolerance=0 |
| led_chase_portc | PASS | 0x3f72 | portc: 01 02 04 08 10 20 40 80 01 02 / step 1000.005 ms (want 1000) / all-zero seen=False / off-tolerance=0 |
| lcd_hello | PASS | 0x3f72 | row1='Hello EasyPIC   ' row2='Count:      5   ' counts seen=[0, 1, 2, 3, 4, 5] 4-bit=True on=True first E pulse at 50.0 ms timing violations=0 |
| mikroc_style | PASS | 0x3f72 | row1='mikroC style    ' PORTD writes start FF FE 7E FE (want FF FE: whole-port then .F0=0) RD7 period ok=True timing violations=0 |
| uart_echo | PASS | 0x3f72 | SPBRG=[129] (9600 @20MHz: 129) TXSTA&0x24 ok=True RCSTA=['0x90'] TX='EasyPIC UART ready\r\nHi!' (greeting + echo of injected 'Hi!') min byte spacing=4769 cyc = 9.17 bit times |
| motor_hbridge | PASS | 0x3f72 | PR2=[249] T2CON=['0x1', '0x5'] CCP1CON=['0x0', '0xc', '0xc'] CCPR1L sequence=[0, 49, 99, 149, 199, 250, 149, 0] (ramp want [0, 49, 99, 149, 199, 250]) RD1:RD0 states=[0, 1, 0, 2, 0] |
| motor_single | PASS | 0x3f72 | PR2=[155] (2 kHz: 155) T2CON=['0x2', '0x6'] (prescale 16, on) CCPR1L=[0, 75] (pot 2.5 V -> 49 % -> 75) |
| adc_lcd | PASS | 0x3f72 | ADCON1=0x8e (right-justified, Fosc/32, AN0 only); 2.5 V -> LCD 511 / 2497 mV; 1.0 V -> LCD 205 / 1001 mV; 4.0 V -> LCD 818 / 3998 mV |
| button_led | PASS | 0x3f72 | RB1 rising edges at cycles [5100343] (want exactly one, ~20 ms after the press at 5,000,000) |
