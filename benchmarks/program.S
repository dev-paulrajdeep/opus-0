.option norvc
.option norelax

.section .text
.globl _start

_start:
    addi x5, x0, 10
    addi x6, x0, 20
    add  x7, x5, x6

    la x8, my_data
    lw x9, 0(x8)

    j .

.section .rodata

.align 2
constant:
    .word 42

message:
    .asciz "OPUS-0"

.section .data

.align 2
my_data:
    .word 100
