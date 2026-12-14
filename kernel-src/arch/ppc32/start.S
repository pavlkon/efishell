.section .text._start
.global _start
_start:
    lis 1, _stack_top@h
    ori 1, 1, _stack_top@l
    addi 1, 1, -32
    bl kcore_main
1:
    b 1b
