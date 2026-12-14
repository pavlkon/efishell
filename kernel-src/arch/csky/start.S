.section .text._start
.global _start
_start:
    lrw r14, _stack_top
    jbsr kcore_main
1:
    wait
    br 1b
