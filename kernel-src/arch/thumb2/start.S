.syntax unified
.thumb
.section .vectors, "a"
.word _stack_top
.word _start + 1

.section .text._start
.global _start
.thumb_func
_start:
    bl kcore_main
1:
    wfi
    b 1b
