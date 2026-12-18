# Tessera/OS Technical Guide

Tessera/OS is a freestanding ARMv5TE cellular automata appliance,
not an emulator of Windows CE or a general-purpose PC OS. The
[user guide](USER_GUIDE.md) covers the reference experience. The
eventual real target is an HP iPAQ h4150: 400 MHz PXA255, 64 MiB SDRAM,
240 x 320 RGB565-class LCD, stylus/buttons and SD. Two deliberately
different builds prevent confusion between emulator and device.

## Architecture and implementation boundaries

| Source | Responsibility |
| --- | --- |
| src/engine.c, engine.h | Portable simulation engine and rule state |
| src/patterns.c | Built-in seed patterns |
| src/appliance.c | Portable UI/controller state, controls and actions |
| src/storage.c | Read-only FAT16/FAT32 and file loading |
| src/runtime.c | Freestanding runtime support |
| platform/versatile/ | Reference boot, board, PL110 LCD, UART, input, MMC |
| platform/pxa255/ | Experimental RAM-only entry, custom handoff and diagnostics |
| tests/ and tools/ | Host, emulator, storage and handoff tests; card image builder |

The 48 x 48 grid supports Life, HighLife, Brian's Brain, Wireworld
and Langton's Ant. Fixed and wrapping edges, patterns, speed, pause,
single step, undo and RAM state are portable appliance operations.
The snapshot representation is CRC checked; RLE is Life/HighLife-only.
An SD pattern or snapshot is limited to 8192 bytes. The reference
FAT reader has no write implementation; QEMU attaches optional
regular images using a temporary snapshot overlay.

## Build and reference emulation

Host tests use C99 and warnings-as-errors; the ARM reference build
uses -march=armv5te, -marm, soft-float, freestanding compilation,
custom linker script and no hosted standard library. The generated
ELF and raw BIN are different representations. The Makefile invokes
qemu-system-arm with versatilepb, arm926, 64 MiB, the kernel ELF
and serial stdio. This provides PL110, PL011, SP804, PL050 and PL181
devices, not the iPAQ's memory map. Override ARM_CC/ARM_OBJCOPY and
QEMU for your own tool installation.

    make
    make test storage-test pxa-test
    make run
    make smoke

The reference emulator tests boot, input, timer and read-only storage.
The host core tests are separate from the emulator and the physical
device.

## PXA255 handoff research

The PXA RAM prototype links at provisional 0xa0100000 within the
0xa0000000 SDRAM bank; that address is not confirmed free on an
actual handheld. A loader must reserve nonoverlapping image, BSS,
stack, boot info, framebuffer and mailbox. The custom TosBootInfo
ABI requires privileged ARM state, IRQ/FIQ masked, MMU and D-cache
off, initialized SDRAM, unrelated DMA stopped, r0 pointing to the
boot-info structure and a preconfigured RGB565 scanout. The
prototype validates ranges/overlap and CPU identity before reading
the PXA OS timer (3.6864 MHz). It does not initialize iPAQ LCD, flash,
GPIO or SD. TosMailbox acknowledges input and reports status,
CPU, timer and simulation counters. It is not HaRET or Linux's ABI.

    make pxa
    python3 -m venv build/venv-pxa
    build/venv-pxa/bin/pip install unicorn==2.1.4
    make pxa-emulate PXA_PYTHON=build/venv-pxa/bin/python

The Unicorn harness runs actual ARM instructions with simulated
framebuffer, timer and mailbox; it is not a complete h4150 emulator.
[Hardware bring-up](HARDWARE.md) records the exact provisional contract,
constraints and references. Do not flash raw BIN/ELF; neither is a
qualified ROM. First verify device identity, ROM and recovery, then
investigate a reversible RAM loader and minimal framebuffer/timer
diagnostic. Later validate LCD, touch/buttons, SD, battery and power,
each on real hardware before claiming support. Record evidence by
source revision, image and model vs physical test.

## Licensing and development

MIT-licensed portable simulation code derives from TesseraGrid Pocket;
see [project origins](POCKET_OS_ORIGINS.md) and the repository license.
Preserve the upstream provenance. Future changes should retain the
specific small appliance purpose, protect patterns and distinguish
host, emulator, simulated peripherals and actual device qualification.
