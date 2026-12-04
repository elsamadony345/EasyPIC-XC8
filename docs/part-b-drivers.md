# EasyPIC-XC8 0.6.0 device driver report

PIC16F877A at 20 MHz, XC8 4.00. Each pair below gives the -O0 and -O2
measurements in that order. Flash and RAM come from the linked example maps and
include the example, compiler startup, shared library code and configured driver
state. They describe complete firmware images. All fit within 4096 words and
184 bytes. Physical bench testing is pending for all seven drivers.

## Example size and stack

| Driver and example | Flash words | RAM bytes | Deepest calls below main |
|---|---:|---:|---:|
| B1 MFRC522 | 2022 / 1870 | 116 / 116 | 4 / 4 |
| B2 R307 | 1744 / 1565 | 102 / 100 | 3 / 3 |
| B3 HC-SR04, one channel | 1748 / 1622 | 95 / 95 | 3 / 3 |
| B4 servo, two channels | 1335 / 1284 | 88 / 88 | 2 / 2 |
| B4 servo, aligned selective build | 510 / 463 | 44 / 44 | 2 / 2 |
| B5 DFPlayer, 64-byte queue | 1308 / 1264 | 144 / 144 | 4 / 4 |
| B6 AT24C256 | 1905 / 1697 | 90 / 90 | 4 / 4 |
| B7 link, UART1 receiver | 1410 / 1318 | 92 / 92 | 2 / 2 |
| B7 link, software transmitter | 1056 / 1031 | 64 / 64 | 2 / 2 |

The hardware UART link transmitter fixture uses 1028 / 1001 words and
58 / 58 RAM bytes. Both Timer1 servo and link receive ISR bodies use zero
calls. The PIC still pushes one return address when it accepts an interrupt.

## Internal depth of every public operation

Depth counts return-stack pushes below the public operation's implementation,
including XC8 arithmetic helpers. Calling a leaf implementation from the
application uses one level. A macro which calls a leaf to initialize hardware
is recorded at internal depth 0. Both optimization levels gave the same
depths in the public-API listings.

| Driver | Depth | Operations |
|---|---:|---|
| MFRC522 | 0 | `RC522_Read`, `RC522_Write` |
| | 1 | `RC522_AntennaOn`, `RC522_Transceive` |
| | 2 | `RC522_Init`, `RC522_Request`, `RC522_Anticoll` |
| | 3 | `RFID_Init`, `RFID_GetCard` |
| R307 | 0 | `fp_send`, `fp_flush`, `fp_read_byte`, `fp_get_reply` |
| | 1 | `fp_command`, `fp_verify_password`, `fp_gen_img`, `fp_img2tz`, `fp_reg_model`, `fp_delete_all` |
| | 2 | `fp_init`, `fp_search_lib`, `fp_store`, `fp_wait_remove`, `fp_save`, `fp_delete`, `fp_count` |
| | 3 | `fp_identify`, `fp_capture`, `fp_enroll` |
| HC-SR04 | 0 | `Sonar_Init`, `Sonar_Present`, `Sonar_FloorMM` |
| | 1 | `Sonar_ReadMM` |
| | 2 | `Sonar_Calibrate`, `Sonar_Update` |
| Servo | 0 | `Servo_Init`, `SERVO_ISR` (inlined), `SERVO_FRAME_START` (flag read) |
| | 1 | `Servo_Set_us` |
| DFPlayer | 0 | `DF_Push`, `DF_Task` |
| | 1 | `DF_Frame`, `DF_Flush` |
| | 2 | `DF_PlayTrack`, `DF_PlayMp3Folder`, `DF_SetVolume` |
| | 3 | `DF_Init` |
| AT24C | 0 | `AT24C_Init` |
| | 3 | `AT24C_Ready`, `AT24C_Read`, `AT24C_Write` |
| Link | 0 | `Link_Init` (either TX mode), `Link_Poll`, `Link_RxIsr` (inlined), `LINK_CHECK` (XOR expression) |
| | 1 | `Link_Init` (RX mode), `Link_Send` (either TX mode) |

## Bench connections and expected results

Use a common ground. In the RC522 and R307 examples, translate 5 V PIC
outputs to 3.3 V with a 2.2 kΩ series resistor and 3.3 kΩ to ground.
For 3.3 V returns to a 5 V PIC, the SN74LS245N bench arrangement uses a
5 V supply, DIR high, /OE low, input on A, output on B and a 2.2 kΩ B-side
pull-up to 5 V. Tie unused A inputs low. Connect indicator LEDs through
series resistors. These pin maps correspond to the standalone examples.

| Example | Wiring | Expected result |
|---|---|---|
| MFRC522 | 3.3 V supply. RC3 → SCK, RC5 → MOSI, RC0 → SDA/SS, RC2 → RST. MISO → RC4 through the up buffer. RC6 → TTL serial receiver at 9600 8N1. | SPI clock 312.5 kHz. The terminal prints the revision, usually 91 or 92, then eight hex digits per four-byte UID presentation. |
| R307 | Power to the module's rating. RC6 → divided sensor RX, sensor TX → buffer → RC7. LEDs on RB0/RB1 and PORTD. | RB0 lights after password verification. RB1 lights after a valid count. PORTD shows the count's low byte, zero for an empty library. The example only queries the sensor. |
| HC-SR04 | 5 V sensor, RD0 → TRIG, ECHO → RD1, RC6 → TTL serial receiver at 9600 8N1. | A target about 170 mm away gives a reading near 170 and lights RB0. With no echo the terminal prints `none`. |
| Servo | RB0 and RB1 → separate servo signal inputs or analyser. Supply servos from a current-rated rail. | A 1 ms pulse on RB0 and a 2 ms pulse on RB1, staggered by about 10 ms. Both repeat at approximately 50 Hz. |
| DFPlayer | RC6 → 1 kΩ → player RX. Connect the speaker across SPK1/SPK2, power the player, and insert a FAT card with `/MP3/0001.mp3`. | After boot, volume is set to 18 and the named track plays once using command 0x12. |
| AT24C256 | RC3/SCL and RC4/SDA each have 4.7 kΩ pull-ups. A0–A2 and WP go to ground. Reserve scratch addresses 0x003F–0x0040. | RB0 lights after both writes. RB1 lights after 0x5A and 0xC3 read back across the page boundary. |
| Link | Wire the software transmitter's RD7 to the receiver's RC7. For hardware TX, use RC6 on the sender. Use compatible levels. | Every half second the software TX example sends `AA 41 12 06` at 9600 8N1. The receiver puts 0x12 on PORTD and toggles RB0. |

## Module checks and commits

| Module | Commit | XC8 matrix | Host checks |
|---|---|---:|---:|
| B1 MFRC522 | `d6e2cbc` | 400/400 | 285/285 |
| B2 R307 | `871b633` | 412/412 | 298/298 |
| B3 HC-SR04 | `cc1db8c` | 442/442 | 304/304 |
| B4 Servo | `b46ef90` | 460/460 | 311/311 |
| B5 DFPlayer | `154ea66` | 470/470 | 316/316 |
| B6 AT24C | `2a7aa56` | 480/480 | 323/323 |
| B7 Link | `372e5a8` | 504/504 | 332/332 |

## Verification evidence

The host models cover UID integrity, R307 two-touch enrolment and malformed
or timed-out replies, four-channel sonar calibration and hysteresis, servo
updates across interrupts, DFPlayer queue wrap and whole-frame rejection,
EEPROM page boundaries and busy NACKs, and link resynchronization after
corruption and receive errors.

At both optimization levels gpsim checked the RC522 transactions, R307
password and count replies, a 1 ms sonar echo followed by a missing echo,
two servo pulse widths and frame intervals, DFPlayer 0x12 output, 24C256
write/readback and link reception and transmission. The Part B baseline passed 60/60 gpsim scenarios at each optimization level
and 14/14 translator checks. The additional aligned-servo example measured rising
edges one instruction cycle apart and 20.077 / 20.073 ms frame periods. Its
ISR makes zero calls. The standard example retains the 10 ms offset.

## SmartParking-XC8 integration

Parking commit `d715289` uses the seven drivers with the existing board wiring.
Board 1 uses Fosc/64 (312.5 kHz) for RFID and keeps the eight fingerprint users
and four guest card IDs. Board 2 uses named DFPlayer tracks in `/MP3`, including
`/MP3/0001.mp3` for guests. It retains the aligned 1443/2000 µs gate pulses,
eight-wrap echo timeout, original log format and LCD text.

| Final firmware | Flash words -O0 / -O2 | RAM bytes -O0 / -O2 | Deepest foreground calls | Interrupt entry | Worst total |
|---|---:|---:|---:|---:|---:|
| Board 1 | 3982 / 3350 | 98 / 98 | 6 | 0 | 6/8 |
| Board 2 | 7914 / 6904 | 233 / 233 | 6 | 1 | 7/8 |

XC8 4.00 built all four images with zero warnings and warning 1393 promoted to
an error. Measurements use the linked maps, call graphs and ROM table dispatches.
The XC8 board host checks passed 24/24 and 26/26, and the mikroC equivalents
passed 22/22 and 54/54. The per-operation depths above cover the seven new
drivers. [Core library depths and math mappings](release-0.5.0.md)

Physical acceptance remains open for the two boards, including logic-level
measurements, servo endpoints, empty-floor calibration, actual audio playback
and EEPROM persistence. The bench procedures above describe each driver check.

## Clean-tag verification

A fresh detached checkout of `v0.6.0` (`8d0a624`) passed
`bash tools/mac_verify.sh` with XC8 4.00 and PIC16Fxxx_DFP 1.8.167.
The verifier reported **508/508, ALL XC8 CHECKS AS EXPECTED**. Each
optimization level covered 61 examples, 181 compile fixtures and 12 feasibility
probes. Examples and compile fixtures produced zero warnings. The feasibility
probes emitted their expected compiler diagnostics. Host checks passed 332/332,
translator tests 14/14, and gpsim passed all 61 scenarios at each optimization
level. The checkout had a clean Git status before and after verification.

Building parking commit `d715289` against that checkout reproduced the size and
stack table above. As an independent check of the build flags, a ten-call fixture
failed with XC8 error 1393 under `-Werror=1393`.

- In gpsim, both Board 1 images sent the missing-RC522 and missing-R307 reports
  followed by the zero-user startup frame on RD7. Board 2 received injected link
  frames on RC7. Its LCD showed the startup and access-denied screens, all 18
  admin messages and the unknown-status fallback. Both Board 2 images sent
  `7E FF 06 12 00 00 02 FE E7 EF` for the denied track.
- A host AT24C256 model checked the parking record layout, restoration of the
  log index after restart, rollover after record 4096, handling of a missing
  device and retention of the write index after a failed transfer.
