# Supported devices

| Device | Status | Notes |
|---|---|---|
| PIC16F877A | **supported** | all modules; tested with XC8 v4.00 + PIC16Fxxx_DFP 1.8.167 |
| PIC16F877 (no A) | rejected at compile time | different config bits (no comparators/CMCON, flash write differences) |
| PIC16F876A / 873A / 874A | planned | same family: needs a device header + pin-availability checks (no PORTD/PORTE on 28-pin parts) |
| PIC16F887 / 886 | planned | ANSEL/ANSELH instead of ADCON1 PCFG, internal oscillator, different config words |
| PIC18F4550 / 452 | not planned for v1 | different core: LAT registers remove the read-modify-write problem |

Adding a device: copy `tools/gen_device.py`'s table, verify every address against the DFP
header with `tools/probe_xc8.sh`, add the `#if defined(_16Fxxx)` branch in `EasyPIC.h`,
and port any module that touches device-specific bits (config, ADC, comparators).
