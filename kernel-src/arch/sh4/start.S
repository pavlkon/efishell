.section .text._start
.global _start
_start:
    mov.l stack_addr, r15
    mov.l main_addr, r0
    jsr @r0
    nop
1:
    sleep
    bra 1b
    nop
.align 4
stack_addr: .long _stack_top
main_addr:  .long kcore_main
