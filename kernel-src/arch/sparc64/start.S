.section .text._start
.global _start
_start:
    /* sparcv9 2047-byte stack bias */
    sethi %hi(_stack_top), %sp
    or %sp, %lo(_stack_top), %sp
    sub %sp, 2047 + 192, %sp
    call kcore_main
    nop
1:
    ba 1b
    nop
