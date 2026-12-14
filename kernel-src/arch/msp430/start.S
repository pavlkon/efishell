.section .text._start
.global _start
_start:
    /* stop watchdog (WDTCTL = 0x0120, WDTPW|WDTHOLD = 0x5a80) */
    mov #0x5a80, &0x0120
    mov #_stack_top, r1
    call #kcore16_main
1:
    bis #0x0010, r2 /* cpuoff */
    jmp 1b

.section .vectors, "a"
    .short _start
