.section .text._start
.global _start
_start:
    larl %r15, _stack_top
    aghi %r15, -160
    brasl %r14, kcore_main
1:
    j 1b

.global s390x_servc
s390x_servc:
    .long 0xb2200023 /* servc %r2, %r3 */
    br %r14

.global s390x_halt_psw
s390x_halt_psw:
    lpswe 0(%r2)
    br %r14
