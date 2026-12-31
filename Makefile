# AVR CAN sensor node -- bare-metal C for the Arduino Uno (ATmega328P)
#
#   make              build node.hex
#   make flash        upload with avrdude (PORT=COM3 by default, e.g. make flash PORT=COM5)
#   make size         memory usage
#   make test         host unit tests (needs a native gcc)
#   make clean

MCU     = atmega328p
F_CPU   = 16000000UL
PORT   ?= COM3
WERROR ?=          # the CI builds with WERROR=-Werror

CC      = avr-gcc
OBJCOPY = avr-objcopy
SIZE    = avr-size

SRCS    = src/main.c drivers/gpio.c drivers/timer.c drivers/uart.c drivers/adc.c \
          drivers/spi.c drivers/mcp2515.c lib/ring_buffer.c lib/can_proto.c
INCS    = -Iinclude -Idrivers -Ilib

CFLAGS  = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -std=c11 -Wall -Wextra $(WERROR) \
          -ffunction-sections -fdata-sections $(INCS)
LDFLAGS = -mmcu=$(MCU) -Wl,--gc-sections

all: node.hex

# Single compiler call: no object directory to create, so the same Makefile
# works from PowerShell, cmd.exe and a Linux shell.
node.elf: $(SRCS) $(wildcard include/*.h drivers/*.h lib/*.h)
	$(CC) $(CFLAGS) $(LDFLAGS) $(SRCS) -o $@

node.hex: node.elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

size: node.elf
	$(SIZE) --format=avr --mcu=$(MCU) $< || $(SIZE) $<

flash: node.hex
	avrdude -c arduino -p m328p -P $(PORT) -b 115200 -U flash:w:node.hex:i

HOST_CC     = gcc
TEST_FLAGS  = -std=c11 -Wall -Wextra -Werror -Iinclude -Ilib

test:
	$(HOST_CC) $(TEST_FLAGS) tests/test_main.c lib/ring_buffer.c lib/can_proto.c -o test_host
	./test_host

ifeq ($(OS),Windows_NT)
clean:
	-del /Q node.elf node.hex test_host test_host.exe 2>NUL
else
clean:
	rm -f node.elf node.hex test_host
endif

.PHONY: all size flash test clean
