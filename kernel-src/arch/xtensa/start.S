.section .reset, "ax"
.global _reset
.align 4
_reset:
    j _start

.section .text._start, "ax"
.global _start
.align 4
_start:
    movi a1, _stack_top
    call0 kcore_main
1:
    waiti 0
    j 1b
