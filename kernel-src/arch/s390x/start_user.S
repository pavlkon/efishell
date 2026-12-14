.section .text._start
.global _start
_start:
    aghi %r15, -160
    brasl %r14, kcore_main
1:
    j 1b
