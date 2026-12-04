# Contributing

1. **Never paste mikroC library source or documentation.** Implement from the Microchip
   datasheet / HD44780 datasheet and describe behaviour in your own words.
2. Every change must keep `bash tools/mac_verify.sh` at `ALL XC8 CHECKS AS EXPECTED`, and
   `make -C tests/host` + `python3 -I tests/host/test_translator.py` passing.
3. Behaviour changes need a gpsim scenario in `tests/simulation/gpsim_check.py`.
4. Do not claim a feature in README/compatibility tables until it builds with XC8 and
   (where possible) passes simulation. Mark anything else NOT VERIFIED.
5. Style: C99, `static` functions in headers, no heap, no hidden ISRs, `EP_`/`ep_` prefix
   for internals, mikroC spelling for public mikroC-equivalent names.
6. `include/devices/*.h` are generated: edit `tools/gen_device.py` and re-run it.
