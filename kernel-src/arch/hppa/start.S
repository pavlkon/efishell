.section .text._start
.global _start
_start:
    ldil L%_stack_top, %r30
    ldo R%_stack_top(%r30), %r30
    bl kcore_main, %r2
    nop
1:
    b 1b
    nop
