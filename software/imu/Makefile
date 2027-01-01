CC      ?= gcc
CFLAGS  ?= -O2 -std=c11 -Wall -Wextra -Werror -pedantic
LDFLAGS ?= -lm

TARGETS := dual_imu_reader fsync_pulse_gen test_icm45686_parser

.PHONY: all test clean
all: $(TARGETS)

dual_imu_reader: dual_imu_reader.c icm45686_regs.h
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

fsync_pulse_gen: fsync_pulse_gen.c
	$(CC) $(CFLAGS) -o $@ $<

test_icm45686_parser: test_icm45686_parser.c icm45686_regs.h
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

test: all
	./test_icm45686_parser
	./dual_imu_reader --mock-test --count 6

clean:
	rm -f $(TARGETS)
