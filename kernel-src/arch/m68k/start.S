.section .text._start
.global _start
_start:
    lea _stack_top, %sp
    jsr kcore_main
1:
    bra 1b
