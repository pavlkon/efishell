.section .text._start
.global _start
_start:
    call kcore_main
    nop
1:
    ba 1b
    nop
