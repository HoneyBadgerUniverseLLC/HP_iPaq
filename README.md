# Tessera/OS

Honey Badger Universe LLC — an experimental dedicated cellular automata system for the HP iPAQ h4150.

The goal is to turn the handheld into a standalone TesseraGrid appliance: boot directly into its simulation interface, without Windows CE or another general-purpose desktop. Initial work uses a freestanding ARMv5TE reference image and a 240 × 320 portrait RGB565 framebuffer. The portable simulation engine is adapted from TesseraGrid Pocket (HP 620LX) under its original MIT license. This is a new project, not a replacement for existing ports.

## Development status

- Conway Life, HighLife, Brian's Brain, Wireworld and Langton's Ant; patterns, random generation, run/pause, step, speed, fixed/wrapping boundary and pixel-based editing.
- Native freestanding C application, portrait controls and touch-event interface.
- QEMU VersatilePB (ARM926EJ-S) is a reference/test platform only. The iPAQ PXA255 board drivers and boot chain are not implemented or qualified.
- No physical-device image is provided; do not flash the emulator binary.

Build locally with the Arm GNU Toolchain: `make`; run `make test`. Start the reference display and serial controls with `make run`; `make smoke` runs the automated QEMU check (QEMU required).

## Physical hardware

The h4150 has a 400 MHz PXA255, 64 MB SDRAM and 240 × 320 16-bit color touchscreen (HP user guide, appendix B). First identify the actual unit and inventory its existing bootloader, ROM and recovery options after the sync cable arrives. Prefer a reversible RAM boot. Do not erase, reflash or alter the stock bootloader without a verified restoration plan. Board-specific LCD, touch, button, timer and power management work remains.

See [hardware roadmap](docs/HARDWARE.md). MIT license.

## First reference boot — 2026-12-17

Host engine and input/render tests passed. The ARMv5TE ELF directly booted in QEMU, reached the app, responded to serial commands for all five rules, ran its timer, and produced a 240 × 320 LCD capture. Touch editing is host-tested only; the physical iPAQ touchscreen is not yet supported. The screenshot captures a paused blinker after three timer-driven generations.

![Reference emulator display](docs/reference-screen.png)
