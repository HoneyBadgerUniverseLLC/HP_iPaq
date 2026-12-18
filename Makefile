CC ?= cc
ARM_CC ?= /Applications/ArmGNUToolchain/14.3.rel1/arm-none-eabi/bin/arm-none-eabi-gcc
ARM_OBJCOPY ?= /Applications/ArmGNUToolchain/14.3.rel1/arm-none-eabi/bin/arm-none-eabi-objcopy
QEMU ?= qemu-system-arm
ifneq ($(SD_IMAGE),)
SD_ARGS = -drive file="$(SD_IMAGE)",if=sd,format=raw,snapshot=on
endif
CFLAGS = -std=c99 -O2 -Wall -Wextra -Werror
ARMFLAGS = -march=armv5te -marm -mfloat-abi=soft -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables -fdata-sections -ffunction-sections -Os
COMMON = src/engine.c src/appliance.c src/patterns.c
HEADERS = src/engine.h src/appliance.h src/patterns.h
.PHONY: all test run smoke
all: build/tessera-versatile.bin
build:
	mkdir -p build
build/host-test: $(COMMON) $(HEADERS) tests/test.c | build
	$(CC) $(CFLAGS) -Isrc $(COMMON) tests/test.c -o $@
test: build/host-test
	./build/host-test
build/tessera-versatile.elf: $(COMMON) $(HEADERS) src/runtime.c platform/versatile/board.c platform/versatile/input.c platform/versatile/input.h platform/versatile/sd.c platform/versatile/sd.h src/storage.c src/storage.h platform/versatile/start.S platform/versatile/link.ld | build
	$(ARM_CC) $(ARMFLAGS) -Isrc -nostdlib -Wl,--gc-sections,--build-id=none,-Map=build/tessera-versatile.map -T platform/versatile/link.ld platform/versatile/start.S platform/versatile/board.c platform/versatile/input.c platform/versatile/sd.c src/storage.c $(COMMON) src/runtime.c -lgcc -o $@
build/tessera-versatile.bin: build/tessera-versatile.elf
	$(ARM_OBJCOPY) -O binary $< $@
run: build/tessera-versatile.elf
	$(QEMU) -M versatilepb -cpu arm926 -m 64M -kernel $< -serial stdio -monitor none -audio none $(SD_ARGS)
smoke: build/tessera-versatile.elf
	python3 tests/qemu_smoke.py

# RAM-only, unqualified PXA255 target. Example link address must be verified
# against the actual boot loader before use; not a program/flash image.
PXA_LOAD_ADDR ?= 0xa0100000
PXAFLAGS = $(filter-out -march=armv5te,$(ARMFLAGS)) -mcpu=xscale
.PHONY: pxa pxa-test
pxa: build/tessera-pxa255-ram.bin
build/pxa-test: tests/pxa_test.c platform/pxa255/handoff.c platform/pxa255/handoff.h | build
	$(CC) $(CFLAGS) -Iplatform/pxa255 platform/pxa255/handoff.c tests/pxa_test.c -o $@
pxa-test: build/pxa-test
	./build/pxa-test
build/tessera-pxa255-ram.elf: $(COMMON) $(HEADERS) src/runtime.c platform/pxa255/board.c platform/pxa255/handoff.c platform/pxa255/handoff.h platform/pxa255/start.S platform/pxa255/link.ld | build
	$(ARM_CC) $(PXAFLAGS) -Isrc -Iplatform/pxa255 -nostdlib -Wl,--gc-sections,--build-id=none,--defsym,TOS_LOAD_ADDR=$(PXA_LOAD_ADDR),-Map=build/tessera-pxa255-ram.map -T platform/pxa255/link.ld platform/pxa255/start.S platform/pxa255/board.c platform/pxa255/handoff.c $(COMMON) src/runtime.c -lgcc -o $@
build/tessera-pxa255-ram.bin: build/tessera-pxa255-ram.elf
	$(ARM_OBJCOPY) -O binary $< $@
.PHONY: pxa-emulate
PXA_PYTHON ?= python3
PXA_NM ?= $(patsubst %objcopy,%nm,$(ARM_OBJCOPY))
pxa-emulate: pxa
	PXA_NM="$(PXA_NM)" PXA_OBJCOPY="$(ARM_OBJCOPY)" $(PXA_PYTHON) tests/pxa_emulate.py
.PHONY: storage-test
build/storage-test: src/storage.c src/storage.h tests/storage_test.c | build
	$(CC) $(CFLAGS) -Isrc src/storage.c tests/storage_test.c -o $@
storage-test: build/storage-test
	./build/storage-test

.PHONY: pxa-plan-test
pxa-plan-test: pxa
	PXA_NM="$(PXA_NM)" PXA_OBJCOPY="$(ARM_OBJCOPY)" $(PXA_PYTHON) tests/pxa_plan_test.py
