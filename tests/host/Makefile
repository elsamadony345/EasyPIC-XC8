# Host-side unit tests (gcc). The PIC itself is tested with XC8 + gpsim (see docs/testing.md).
CFLAGS = -std=c11 -Wall -Wextra -Wno-unknown-pragmas -Wno-unused-function -I mock -I ../../include
MODULES = LINK AT24C DFPLAYER SERVO HCSR04 R307 RC522 BUILTINS SPI_ACTIVE PRINTOUT MEMORY_MANAGER MMC CANSPI TOUCH_PANEL SPI_T6963C SPI_GLCD SPI_LCD8 SPI_LCD S1D13700 T6963C GLCD EXPANDER FLASH RS485 PS2 MANCHESTER ONEWIRE SOFT_SPI SOFT_I2C
MODULE_TESTS = $(addprefix ../../build/host/test_logic_,$(MODULES))
test: $(MODULE_TESTS) test_logic test_logic_i2c test_logic_keypad
	@set -e; for binary in $(MODULE_TESTS); do "$$binary"; done
	./test_logic_keypad
	./test_logic_i2c
	./test_logic
HOST_SOURCES = test_logic.c mock_defs.c mock/xc.h $(wildcard ../../include/*.h ../../include/*/*.h ../../include/easypic/detail/*)
test_logic: $(HOST_SOURCES)
	$(CC) $(CFLAGS) -o $@ test_logic.c mock_defs.c -lm
test_logic_i2c: $(HOST_SOURCES)
	$(CC) $(CFLAGS) -DEP_TEST_I2C_ONLY -o $@ test_logic.c mock_defs.c -lm
test_logic_keypad: $(HOST_SOURCES)
	$(CC) $(CFLAGS) -DEP_TEST_KEYPAD_ONLY -o $@ test_logic.c mock_defs.c -lm
../../build/host/test_logic_%: $(HOST_SOURCES)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -DEP_TEST_$*_ONLY -o $@ test_logic.c mock_defs.c -lm
clean:
	rm -f $(MODULE_TESTS)
	rm -f test_logic test_logic_i2c test_logic_keypad
.PHONY: test clean
