.section .text._start
.global _start
.set noreorder
_start:
    la $sp, _stack_top
    la $t9, kcore_main
    jalr $t9
    nop
1:
    b 1b
    nop
