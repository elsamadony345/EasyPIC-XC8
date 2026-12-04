# Host-side unit tests (gcc). The PIC itself is tested with XC8 + gpsim (see docs/testing.md).
CFLAGS = -std=c11 -Wall -Wextra -Wno-unknown-pragmas -Wno-unused-function -I mock -I ../../include
test: test_logic
	./test_logic
test_logic: test_logic.c mock_defs.c mock/xc.h $(wildcard ../../include/*.h ../../include/*/*.h)
	$(CC) $(CFLAGS) -o $@ test_logic.c mock_defs.c
clean:
	rm -f test_logic
.PHONY: test clean
