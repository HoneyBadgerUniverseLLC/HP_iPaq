# HP iPAQ h4150 hardware bring-up

Target: Intel PXA255 ARMv5TE, 400 MHz; 64 MB SDRAM; 240 x 320 RGB565-class panel; stylus, navigation and application buttons; SD slot. HP reference: https://h10032.www1.hp.com/ctg/Manual/c00046424.pdf (Appendix B).

Do not conflate the emulator board and iPAQ. QEMU VersatilePB uses PL110-compatible LCD, PL011 UART, SP804 timer, PL050 KMI and PL181 MMC; none are assumptions about the iPAQ. Its register map lives in platform/versatile. The FAT reader and appliance are portable.

## RAM-only prototype — 0.2 Alpha

The prototype in platform/pxa255 is linked at example address 0xa0100000 inside the PXA255 SDRAM bank beginning at 0xa0000000. This is not a confirmed free region on an actual unit. Override with make -B pxa PXA_LOAD_ADDR=... only after verifying the loader's memory map. The image, BSS and stack must all be reserved and disjoint from the boot-info block, framebuffer and mailbox.

The custom ABI is defined in handoff.h and is **not** HaRET's or Linux's boot protocol. A future board-aware loader must enter in privileged ARM state with IRQ/FIQ masked, MMU and D-cache off, SDRAM initialized and unrelated DMA stopped; r0 points to the physical TosBootInfo. The loader must establish safe, continuous RGB565 LCD scanout and supply the physical framebuffer address, byte stride and reserved length. Validity guards reject malformed, overlapping or out-of-range addresses before use. The PXA255 CPU identity is checked before accessing its free-running OS timer (OSCR, 3.6864 MHz); the timer is read only. The prototype does not configure LCD registers, GPIO, flash or any other peripheral.

The diagnostic TosMailbox contains status, CPU identity, timer and simulation counters, and a single acknowledged input event. A test harness can supply keys or touch coordinates; the physical touchscreen is not yet connected. There is no persistent storage on this target. The Unicorn PXA255 test executes the actual ARM binary with simulated SDRAM, framebuffer, timer and mailbox; it does not emulate the complete h4150 or qualify hardware.

References:
- Intel PXA255 Processor Developer's Manual: https://media.digikey.com/pdf/Data%20Sheets/Intel%20PDFs/PXA255_Man.pdf (memory map and OS timer).
- Linux ARM boot protocol, a separate ABI: https://docs.kernel.org/6.5/arch/arm/booting.html

## When the cable arrives

1. Identify the exact unit, ROM version, connection and existing bootloader. Back up user data; establish an independently verified stock ROM/recovery procedure. Do not erase or flash.
2. Investigate an appropriate reversible loader path from the existing CE environment. Verify memory layout, usable RAM, entry protocol and recovery. Implement a loader adapter for the custom handoff, or change the handoff as needed for the verified loader. Start with a minimal RAM-only framebuffer/timer diagnostic.
3. Qualify the actual LCD controller, DMA descriptors, scanout format, panel timings and backlight. Identify touchscreen controller and buttons; implement and calibrate the real events. Use known board evidence, not guessed GPIO settings.
4. Derive real SD-controller read-only access, then reuse the FAT reader. Investigate battery, power-off and suspend/resume.
5. After reversible RAM-boot qualification and a verified recovery plan, consider persistent direct boot. The eventual aim is a standalone Tessera/OS appliance, not a Windows CE application; keep the stock system intact until that path is proven.

## Offline loader-planning research

The host-only `tools/pxa_ram_plan.py` reads the built ELF symbols and checks
that the raw binary matches it byte for byte. Its planner checks the entire
image/BSS/stack reservation, boot-info block, framebuffer, mailbox and
caller-supplied extra SDRAM reservations (for example LCD DMA descriptors).
It does not discover physical RAM, decide which addresses are safe on the
iPAQ, access hardware, emit flash media or implement HaRET's ABI. Its mock
boot-info serializer is used only by the emulator; readiness flags are
synthetic, not a physical-board assertion.

Run `make pxa-plan-test pxa-emulate` with the ARM toolchain available.
A second synthetic address can be tested with
`make -B PXA_LOAD_ADDR=0xa0400000 pxa-plan-test pxa-emulate`.
Set ARM_CC and ARM_OBJCOPY for the installed toolchain; override PXA_NM
if needed. Rebuild with -B when changing PXA_LOAD_ADDR. The alternate
address is a test of link-time placement, not runtime relocation and
not a proposed hardware address.

The factory h4150 ROM (1.00.07 ENG on the unit under study) still needs
an independently verified readback and recovery path. The RAM-only
hardware entry, LCD DMA state, physical memory reservations and touch
controller remain unqualified. Do not deploy these test images to the
device or modify its ROM based on emulator results.
