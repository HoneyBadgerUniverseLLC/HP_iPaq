/* SPDX-License-Identifier: MIT */
/* A configurable SDRAM-only example address. Not a proven iPAQ load address. */
ENTRY(_start)
PHDRS { code PT_LOAD FLAGS(5); ram PT_LOAD FLAGS(6); }
SECTIONS {
 . = TOS_LOAD_ADDR;
 __image_begin = .;
 .text : { KEEP(*(.text.start)) *(.text*) *(.rodata*) } :code
 . = ALIGN(8);
 .data : { *(.data*) } :ram
 . = ALIGN(8);
 __bss_start = .;
 .bss (NOLOAD) : { *(.bss*) *(COMMON) } :ram
 . = ALIGN(8);
 __bss_end = .;
 . += 32768;
 __stack_top = .;
 ASSERT(__image_begin >= 0xa0000000 && __stack_top <= 0xa4000000, "Not in PXA bank 0 SDRAM")
 /DISCARD/ : { *(.comment) *(.note*) *(.ARM.exidx*) *(.ARM.extab*) }
}
