.section .text._start
.global _start
_start:
    set _stack_top, %sp
    sub %sp, 96, %sp
    mov %sp, %fp
    call kcore_main
    nop
1:
    ba 1b
    nop
