/* SPDX-License-Identifier: MIT */
/* Emulator RAM only; deliberately NOT an iPAQ address map. */
ENTRY(_start)
PHDRS { code PT_LOAD FLAGS(5); ram PT_LOAD FLAGS(6); }
SECTIONS {
 . = 0x10000;
 .text : { KEEP(*(.text.start)) *(.text*) *(.rodata*) } :code
 . = ALIGN(4);
 .data : { *(.data*) } :ram
 . = ALIGN(8);
 __bss_start = .;
 .bss (NOLOAD) : { *(.bss*) *(COMMON) } :ram
 . = ALIGN(8);
 __bss_end = .;
 . += 16384;
 __stack_top = .;
 /DISCARD/ : { *(.comment) *(.note*) *(.ARM.exidx*) *(.ARM.extab*) }
}
