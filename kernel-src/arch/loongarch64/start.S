.section .text._start
.global _start
_start:
    la.local $sp, _stack_top
    bl kcore_main
1:
    idle 0
    b 1b
