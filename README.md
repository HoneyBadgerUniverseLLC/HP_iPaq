# Tessera/OS

Honey Badger Universe LLC — an experimental dedicated cellular automata system for the HP iPAQ h4150.

The goal is to turn the handheld into a standalone TesseraGrid appliance: boot directly into its simulation interface, without Windows CE or another general-purpose desktop. The freestanding ARMv5TE reference image uses a 240 × 320 portrait RGB565 framebuffer. The portable simulation engine is adapted from TesseraGrid Pocket (HP 620LX) under its original MIT license. This is a new system, not a replacement for existing TesseraGrid ports. See the [original Pocket/OS project notes](docs/POCKET_OS_ORIGINS.md).

## 0.2 Alpha — development snapshot

- Conway Life, HighLife, Brian's Brain, Wireworld and Langton's Ant; 48 × 48 grid, 12 catalog patterns, random generation, run/pause, step, four speeds, fixed/wrapping boundary and continuous stylus editing.
- Native freestanding C, two pages of portrait controls, undo and a volatile RAM save/load slot.
- Life/HighLife RLE import/export over the reference serial port; CRC-checked binary snapshots for all five rules.
- Read-only FAT16/FAT32 root-directory reader, with virtual SD card loading of `TESSERA.RLE` and `TESSERA.SAV` on QEMU VersatilePB.
- Graphical keyboard and mouse-as-stylus on the reference board.
- Separately linked PXA255 RAM-handoff prototype with framebuffer inheritance, OS timer and a diagnostic input mailbox. Its code executes in a PXA255 CPU model with simulated peripherals, not on the iPAQ itself.

![Reference emulator display](docs/reference-screen.png)

*Actual QEMU VersatilePB reference screen, paused on the Pulsar pattern. Not a photograph of physical iPAQ hardware.*

## Build and run

Install the Arm GNU Toolchain, a host C compiler, Python 3 and QEMU. The Makefile defaults to the Mac Studio's Arm GNU Toolchain path; on Linux or another installation, override `ARM_CC=arm-none-eabi-gcc ARM_OBJCOPY=arm-none-eabi-objcopy`.

```sh
make
make test storage-test pxa-test
make run
make smoke
```

In the QEMU display use the keyboard or click/drag the mouse as a stylus. In the serial console press `?` for state; Space runs/pauses, N steps, M changes rule, P cycles seeds, H switches control pages. O undoes, V/L save/load RAM. I imports RLE (finish with Ctrl-D, Escape cancels), U exports. J/K load RLE/snapshot from a virtual SD card.

To create a **new regular file** containing a sample virtual card, prepare a Life RLE file and run:

```sh
python3 tools/mkpatterncard.py build/patterns.img sample.rle
make run SD_IMAGE=build/patterns.img
```

An optional `--snapshot file.sav` adds a Tessera/OS snapshot. The reader only accepts the files named above (maximum 8192 bytes each); it does not write to the card. QEMU uses a temporary snapshot overlay to protect the backing image. RAM saves do not survive restart.

## PXA255 prototype

```sh
make pxa
python3 -m venv build/venv-pxa
build/venv-pxa/bin/pip install unicorn==2.1.4
make pxa-emulate PXA_PYTHON=build/venv-pxa/bin/python
```

The above builds a RAM-only experiment and runs its instructions with mock peripherals. The link address is provisional and the custom boot ABI requires a loader adapter. This is **not** a flashable ROM, CE executable, or a qualified iPAQ boot image. Do not flash either target.

## Physical hardware

The target h4150 has a 400 MHz PXA255, 64 MB SDRAM and 240 × 320 16-bit color touchscreen. First inventory the actual unit, ROM and recovery options after the sync cable arrives. Prefer a reversible RAM boot. The iPAQ-specific loader, LCD initialization, real touch/buttons, SD controller and power management are still outstanding. See the [hardware roadmap](docs/HARDWARE.md).

## Verification — 2026-12-17

The host simulation, pattern and snapshot tests, FAT reader tests, and PXA handoff/timer tests passed. The freestanding reference image booted in QEMU, accepted graphical keyboard/mouse and serial input, advanced the simulation timer, loaded both SD files without changing the card image, and produced a 240 × 320 LCD capture. The separate PXA255 instruction-execution test passed valid/invalid handoff, timer, input mailbox and framebuffer checks. No physical iPAQ has been connected or modified.

MIT license.
