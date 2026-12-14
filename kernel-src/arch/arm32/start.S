.section .text._start
.global _start
_start:
    /* enable cp10/cp11 and vfp/neon */
    mrc p15, 0, r0, c1, c0, 2
    orr r0, r0, #(0xf << 20)
    mcr p15, 0, r0, c1, c0, 2
    isb
    mov r0, #0x40000000
    vmsr fpexc, r0
    ldr sp, =_stack_top
    bl kcore_main
1:
    wfe
    b 1b
