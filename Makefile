CC ?= cc
ARM_CC ?= /Applications/ArmGNUToolchain/14.3.rel1/arm-none-eabi/bin/arm-none-eabi-gcc
ARM_OBJCOPY ?= /Applications/ArmGNUToolchain/14.3.rel1/arm-none-eabi/bin/arm-none-eabi-objcopy
QEMU ?= qemu-system-arm
CFLAGS = -std=c99 -O2 -Wall -Wextra -Werror
ARMFLAGS = -march=armv5te -marm -mfloat-abi=soft -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables -fdata-sections -ffunction-sections -Os
COMMON = src/engine.c src/appliance.c
HEADERS = src/engine.h src/appliance.h
.PHONY: all test run smoke
all: build/tessera-versatile.bin
build:
	mkdir -p build
build/host-test: $(COMMON) $(HEADERS) tests/test.c | build
	$(CC) $(CFLAGS) -Isrc $(COMMON) tests/test.c -o $@
test: build/host-test
	./build/host-test
build/tessera-versatile.elf: $(COMMON) $(HEADERS) src/runtime.c platform/versatile/board.c platform/versatile/start.S platform/versatile/link.ld | build
	$(ARM_CC) $(ARMFLAGS) -Isrc -nostdlib -Wl,--gc-sections,--build-id=none,-Map=build/tessera-versatile.map -T platform/versatile/link.ld platform/versatile/start.S platform/versatile/board.c $(COMMON) src/runtime.c -lgcc -o $@
build/tessera-versatile.bin: build/tessera-versatile.elf
	$(ARM_OBJCOPY) -O binary $< $@
run: build/tessera-versatile.elf
	$(QEMU) -M versatilepb -cpu arm926 -m 64M -kernel $< -serial stdio -monitor none -audio none
smoke: build/tessera-versatile.elf
	python3 tests/qemu_smoke.py
