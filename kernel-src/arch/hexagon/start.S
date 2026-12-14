.section .text._start
.global _start
_start:
    call kcore_main
1:
    jump 1b
