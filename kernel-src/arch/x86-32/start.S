.section .multiboot, "a"
.align 4
.long 0x1badb002
.long 0x00000000
.long -(0x1badb002 + 0x00000000)

.section .text._start
.global _start
_start:
    cli
    movl $_stack_top, %esp
    call kcore_main
1:
    hlt
    jmp 1b
