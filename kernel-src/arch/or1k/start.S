.section .text._start
.global _start
_start:
    l.movhi r1, hi(_stack_top)
    l.ori r1, r1, lo(_stack_top)
    l.jal kcore_main
    l.nop
1:
    l.nop 1 /* or1k-sim exit */
    l.j 1b
    l.nop
