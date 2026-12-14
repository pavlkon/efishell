.section .text._start
.global _start
_start:
    la sp, _stack_top
    call kcore_main
1:
    j 1b
