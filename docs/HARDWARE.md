# HP iPAQ h4150 hardware bring-up

Target: Intel PXA255 ARMv5TE, 400 MHz; 64 MB SDRAM; 240 x 320 RGB565-class panel; stylus, navigation and application buttons; SD slot. HP reference: https://h10032.www1.hp.com/ctg/Manual/c00046424.pdf (Appendix B).

Do not conflate the emulator board and iPAQ. The reference target is QEMU VersatilePB, with PL110-compatible LCD, PL011 UART and SP804 timer (QEMU hw/arm/versatilepb.c and hw/display/pl110.c). Its register map and RAM address are intentionally isolated in platform/versatile.

1. Await data cable; identify board, bootloader and existing ROM version. Establish a verified stock backup and recovery procedure. Use reversible RAM loading first if possible.
2. Implement a separately linked PXA255 entry with verified physical memory and boot ABI. Confirm RAM, UART and timer before enabling drivers. No guessed GPIO settings or unsafe flash writes.
3. Qualify panel timings, DMA descriptor layout, pixel format, backlight and touchscreen controller; calibrate stylus. Existing portable app touch-event interface is ready for a board adapter.
4. Physical button handling, SD pattern files, suspend/resume, battery and safe power-off. Preserve independent recovery control.
5. Only after RAM-boot qualification and backup/recovery verification consider a persistent direct-boot path. The original OS remains untouched until then.
