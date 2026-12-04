# SimulIDE guide

Tested circuit layout for the examples (SimulIDE 1.x). Simulation results inside this
repository come from **gpsim**, not SimulIDE; the SimulIDE steps below are the manual check.
Status: **NOT VERIFIED in SimulIDE by the maintainers' CI** - please report results.

## 1. Build first, then load the *new* HEX

1. MPLAB X: **Clean and Build** (hammer + broom). Wait for `BUILD SUCCESSFUL`.
2. HEX path: `<project>.X/dist/default/production/<project>.X.production.hex`
   (`default/debug/...` is the *debug* build - don't load that one).
3. SimulIDE: right-click the PIC > **Load firmware** > pick that file. After every rebuild,
   right-click > **Reload firmware** (SimulIDE does not watch the file). If behaviour does not
   change after an edit, you are almost certainly running the old HEX.

## 2. MCU settings (right-click the PIC > Properties)

| Property | Set to |
|---|---|
| Model | PIC16F877A (search "877" in the component list, under Micro > PIC) |
| Frequency | **20 MHz** - must equal `_XTAL_FREQ` |
| Config word / WDT | comes from the HEX (EasyPIC sets WDT off). If your SimulIDE version has a separate "Enable WDT" checkbox, leave it off |

If the log shows `McuWdt::runEvent - Watchdog Reset`, the HEX has no config word -> you
are not including EasyPIC.h, defined `EASYPIC_NO_CONFIG` without your own pragmas, or
loaded an old HEX.

## 3. Wiring

* LEDs: PIC pin -> resistor (220-330 R) -> LED anode, LED cathode -> Ground. In SimulIDE
  the LED's flat side/cathode goes to ground; a reversed LED simply never lights.
* Power: SimulIDE powers the MCU internally in most versions; if your version shows VDD/VSS
  pins as unconnected and nothing runs, wire VDD to a 5 V rail and VSS to Ground.
* MCLR (pin 1): tie to 5 V through 10 k if your version exposes it.
* LCD: use *Hd44780* (Outputs > Displays). Wire RS, En, D4-D7 per `lcd.h`; RW to Ground.
* UART: *Serial Term* (Other) or *Serial Port*; connect its TX to RC7 and RX to RC6; 9600 baud.
* Potentiometer for ADC: ends to 5 V and Ground, wiper to RA0.
* Motor: SimulIDE's *DC Motor* driven from an *L298*/H-bridge block if your version has one,
  or watch RC2 with the *Oscope* to see the PWM.

## 4. Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Nothing lights | wrong PIC model, no firmware loaded, LED reversed, sim not started | check each; press the power button |
| `Watchdog Reset` repeating | no config word in HEX | include EasyPIC.h; rebuild; reload |
| Only first LED, then restarts | same as above (WDT) or brown-out | same |
| Everything 5x too slow | SimulIDE at 4 MHz, `_XTAL_FREQ` 20 MHz | set both to 20 MHz |
| Change has no effect | old HEX loaded / debug HEX | Clean and Build, Reload firmware |
| PORTA/PORTE input always 0 | pins are analog | `EasyPIC_AllDigital();` |
| RA4 LED never lights | open-drain pin | use another pin or add pull-up |
| LCD blank | contrast, RW not grounded, wrong pins, init too early | check wiring; library waits 50 ms |
| LCD shows black boxes | init never happened | check RS/EN pins match `lcd.h` |
| UART garbage | baud / clock mismatch | 9600 both sides, 20 MHz both sides |
| Motor never turns | ENA jumper still on / EN not on RC2 / no common GND | see hardware-notes.md |
| Config bits used 0h in build log | no `#pragma config` | include EasyPIC.h (it sets them) |
