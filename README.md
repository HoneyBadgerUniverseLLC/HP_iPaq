# Tessera/OS

**A dedicated cellular automata operating system for the HP iPAQ h4150.**

![Status](https://img.shields.io/badge/status-0.2%20Alpha-orange) ![License](https://img.shields.io/badge/license-MIT-blue) ![Target](https://img.shields.io/badge/target-ARMv5TE-lightgrey)

Tessera/OS is a small, experimental operating system built around a single purpose: exploring cellular automata on a classic handheld computer. The eventual goal is to boot directly into TesseraGrid, without Windows CE or a general-purpose desktop.

Written in freestanding C, it adapts the MIT-licensed simulation engine from TesseraGrid Pocket for the HP Jornada 620LX. It is an independent project within the TesseraGrid family, developed by Honey Badger Universe LLC.

![Tessera/OS running in QEMU](docs/reference-screen.png)

*Actual 240 x 320 reference emulator display, showing the Pulsar pattern. Physical iPAQ boot is not yet supported.*

## What works today

- Conway's Game of Life, HighLife, Brian's Brain, Wireworld and Langton's Ant.
- 48 x 48 simulation grid, 12 built-in patterns, random seeds, fixed or wrapping boundaries.
- Run, pause, single-step, four speeds, stylus editing and undo.
- Portrait interface with two control pages and a volatile RAM save/load slot.
- Life/HighLife RLE import and export over serial; CRC-checked snapshots for all five rules.
- Read-only FAT16/FAT32 pattern and snapshot loading from a virtual SD card.
- Freestanding ARM reference image with graphical keyboard and mouse-as-stylus input in QEMU.

## Target hardware and current status

| HP iPAQ h4150 | Specification |
| --- | --- |
| Processor | Intel PXA255, 400 MHz (ARMv5TE) |
| Memory | 64 MB SDRAM |
| Display | 240 x 320, 16-bit color touchscreen |
| Input | Stylus and hardware buttons |
| Storage | SD slot |

The QEMU VersatilePB reference image boots and runs the simulation. A separate PXA255 RAM-handoff prototype executes in a CPU model with simulated framebuffer, timer and input peripherals. Neither is a qualified physical iPAQ boot image.

The next step is a reversible RAM boot on the actual handheld, followed by native LCD, touch, button, SD and power-management support. Persistent direct boot comes later, once recovery is established. **Do not flash either current image.**

## Build and run

Requirements: Arm GNU Toolchain, host C compiler, Python 3 and QEMU. The Makefile defaults to the development machine's toolchain path; override `ARM_CC=arm-none-eabi-gcc ARM_OBJCOPY=arm-none-eabi-objcopy` if needed.

```sh
make
make test storage-test pxa-test
make run
make smoke
```

Use the graphical keyboard or mouse in QEMU. Serial console controls:

| Key | Action |
| --- | --- |
| Space / N | Run or pause / single-step |
| M / P / H | Change rule / cycle patterns / switch control pages |
| O / V / L | Undo / save to RAM / load from RAM |
| I / U | Import / export RLE |
| J / K | Load RLE / snapshot from virtual SD |
| ? | Show state |

Finish serial RLE import with Ctrl-D; Escape cancels. RAM saves do not survive restart.

### Virtual SD card

```sh
python3 tools/mkpatterncard.py build/patterns.img sample.rle
make run SD_IMAGE=build/patterns.img
```

Create a new regular image file, not a physical device. Optional `--snapshot file.sav` adds a snapshot. The reader accepts `TESSERA.RLE` and `TESSERA.SAV` (up to 8192 bytes each). It is read-only; QEMU also uses a temporary snapshot overlay.

### PXA255 RAM prototype

```sh
make pxa
python3 -m venv build/venv-pxa
build/venv-pxa/bin/pip install unicorn==2.1.4
make pxa-emulate PXA_PYTHON=build/venv-pxa/bin/python
```

This is a RAM-only experiment with a provisional link address and custom loader ABI, not a CE executable or flashable ROM.

## Development notes

Host engine, storage and PXA handoff tests passed on December 17, 2026, along with QEMU boot, input, timer and read-only SD checks. Physical hardware has not yet been connected or modified.

- [Hardware bring-up roadmap](docs/HARDWARE.md)
- [Pocket/OS project origins](docs/POCKET_OS_ORIGINS.md)

## License

[MIT](LICENSE) - Honey Badger Universe LLC.

An independent, non-commercial hobby project. Because it works... 'nuff said.
