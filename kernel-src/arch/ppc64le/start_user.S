.section .text._start
.global _start
_start:
    bl 1f
1:
    mflr 2
    addis 2, 2, (.TOC.-1b)@ha
    addi 2, 2, (.TOC.-1b)@l
    addi 1, 1, -64
    bl kcore_main
    nop
2:
    b 2b
