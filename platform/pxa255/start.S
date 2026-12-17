/* SPDX-License-Identifier: MIT */
.syntax unified
.arm
.section .text.start,"ax"
.global _start
_start:
    /* Loader must already enter in ARM supervisor mode, MMU and D-cache off.
       No flash, GPIO, clock-control or display register writes. */
    mrs r1, cpsr
    and r2, r1, #0x1f
    cmp r2, #0x13
    bne stop
    mrc p15, 0, r2, c1, c0, 0
    tst r2, #5
    bne stop
    orr r1, r1, #0xc0
    msr cpsr_c, r1
    tst r0, #3
    bne stop
    ldr r1, =0xa0000000
    cmp r0, r1
    blo stop
    ldr r1, =0xa3ffffc8
    cmp r0, r1
    bhi stop
    ldr r1, =__image_begin
    add r2, r0, #56
    cmp r2, r1
    bls valid
    ldr r1, =__stack_top
    cmp r0, r1
    blo stop
valid:
    mov r4, r0
    ldr sp, =__stack_top
    ldr r0, =__bss_start
    ldr r1, =__bss_end
    mov r2, #0
1:  cmp r0, r1
    strlo r2, [r0], #4
    blo 1b
    mov r0, r4
    bl pxa_boot_main
stop:
    b stop
