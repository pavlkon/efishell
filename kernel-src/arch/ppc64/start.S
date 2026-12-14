.section .text._start
.global _start
_start:
    lis 1, _stack_top@ha
    addi 1, 1, _stack_top@l
    addi 1, 1, -64
    bl 1f
1:
    mflr 2
    addis 2, 2, (.TOC.-1b)@ha
    addi 2, 2, (.TOC.-1b)@l
    bl kcore_main
    nop
2:
    b 2b
