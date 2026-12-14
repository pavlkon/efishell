.section .text._start
.global _start
_start:
    br $29, 1f
1:
    ldgp $29, 0($29)
    lda $30, _stack_top
    bsr $26, kcore_main
2:
    call_pal 0
    br 2b
