/* SPDX-License-Identifier: MIT */
.syntax unified
.arm
.section .text.start,"ax"
.global _start
_start:
    msr cpsr_c, #0xd3
    ldr sp, =__stack_top
    ldr r0, =__bss_start
    ldr r1, =__bss_end
    mov r2, #0
1:  cmp r0, r1
    strlo r2, [r0], #4
    blo 1b
    bl boot_main
2:  b 2b
