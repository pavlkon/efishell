.section .text._start
.global _start
.set noreorder
_start:
    dla $sp, _stack_top
    dla $t9, kcore_main
    jalr $t9
    nop
1:
    b 1b
    nop
