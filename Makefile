# Host (PC) targets. The firmware itself is built in Keil uVision /
# STM32CubeIDE with the Standard Peripheral Library (see docs/build.md).

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -Werror
SAN     = -g -fsanitize=address,undefined -fno-omit-frame-pointer

APP_SRC = firmware/app/door_lock.c firmware/app/card_store.c firmware/app/settings.c
FW_SRC  = firmware/main.c $(wildcard firmware/drivers/*.c)

.PHONY: test check-firmware all clean

all: test check-firmware

# Logic tests on the PC with a simulated flash
test:
	@mkdir -p build
	$(CC) $(CFLAGS) $(SAN) -Ifirmware/app -Itests $(APP_SRC) tests/fake_flash.c \
	    tests/test_main.c -o build/test_runner
	./build/test_runner

# Compile every firmware file against an SPL stub header (syntax/type check)
check-firmware:
	@for f in $(FW_SRC); do \
	    $(CC) $(CFLAGS) -Wno-unused-parameter -fsyntax-only -Itests/stubs \
	        -Ifirmware/app -Ifirmware/drivers $$f || exit 1; \
	done
	@echo "firmware: all files compile against the SPL interface"

clean:
	rm -rf build
