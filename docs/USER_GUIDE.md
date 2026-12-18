# Tessera/OS User Guide

Tessera/OS is a dedicated cellular automata appliance for the classic
HP iPAQ h4150. Rather than a general-purpose desktop, it is designed
to let you play with patterns, experiment with rules and observe how
small local decisions create surprising systems. The current 0.2
alpha runs in a reference ARM emulator; it is **not** a physical iPAQ
boot image and must not be flashed to an iPAQ.

## Try it safely on your computer

You need Make, a host C compiler, Arm GNU Toolchain, Python 3 and
QEMU with ARM system emulation. Use the source repository and from
its root:

    make ARM_CC=arm-none-eabi-gcc ARM_OBJCOPY=arm-none-eabi-objcopy
    make run ARM_CC=arm-none-eabi-gcc ARM_OBJCOPY=arm-none-eabi-objcopy

If the tools are not on PATH, set the actual compiler/objcopy paths
as described in the README. QEMU runs a VersatilePB reference board
and shows a 240 x 320 portrait display; it does not emulate the exact
iPAQ. Click the simulated controls with the mouse as a stylus or
use the keyboard. You can use the serial console too.

## Your first Life experiment

Choose Conway's Game of Life using M (cycles rules), and P to cycle
built-in patterns. Try a blinker or glider. Press Space to run/pause
and N to advance one generation while paused. Observe population and
generation. A blinker repeats; a glider travels through the grid.
Click cells with the virtual stylus to edit while experimenting.
Change between fixed and wrapping boundaries using the interface
and compare what happens at an edge. Move through rules and patterns
independently rather than assuming each rule behaves like Life.

| Key | Action |
| --- | --- |
| Space / N | Run/pause / single step |
| M / P | Change rule / cycle built-in patterns |
| H | Switch control pages |
| O | Undo |
| V / L | Save current state to the RAM slot / load |
| I / U | Import / export Life or HighLife RLE via serial |
| J / K | Load RLE / snapshot from virtual SD |
| ? | Show state |

Choose four speeds, random seeds or a different rule using the
interface. Brian's Brain, Wireworld and Langton's Ant are not Life
and exhibit different dynamics. The 48 x 48 grid keeps experiments
small and comprehensible.

## Keep a pattern

Use V to save one state temporarily and L to recover it; RAM saves
disappear when the emulator closes. To retain a Life or HighLife
pattern, export RLE through the serial console and save the resulting
text on your computer. Import via I, send the RLE text, then Ctrl+D
to finish or Escape to cancel. Snapshot loading is CRC checked;
a CRC is not a security signature.

To practice read-only virtual SD loading, prepare a valid RLE text
file named sample.rle on your computer and create a **new regular
image file**, not a real disk:

    python3 tools/mkpatterncard.py build/patterns.img sample.rle
    make run SD_IMAGE=build/patterns.img

The image builder places TESSERA.RLE and can optionally include
TESSERA.SAV with --snapshot. In the program, J loads RLE and K
loads a snapshot if present. The emulator SD reader is read-only;
do not expect it to store new patterns. Keep your original RLE
files on the host.

## Physical iPAQ owners

Keep Windows CE and existing data intact. The separate PXA255
RAM-only handoff prototype runs in a CPU model with simulated
peripherals, not a tested iPAQ. There is no installable ROM, CE
executable or qualified hardware loader. Do not flash either image.
Read [hardware bring-up](HARDWARE.md) if you want to understand the
future reversible RAM boot plan.

If the emulator does not boot, verify Armv5TE compiler and ARM QEMU
availability and check the build log. If an import fails, check its
format, file size and rule; RLE is limited to Life/HighLife. If saved
state disappears after closing QEMU, that is expected for RAM saves.

[Technical guide](TECHNICAL_GUIDE.md) | [Hardware bring-up](HARDWARE.md) |
[Project origins](POCKET_OS_ORIGINS.md).
