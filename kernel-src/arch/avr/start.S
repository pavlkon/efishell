.section .text._start
.global _start
_start:
    /* atmega2560 ramp/sp init (SPL=0x3d, SPH=0x3e -> 0x21ff) */
    eor r1, r1
    out 0x3f, r1
    ldi r28, 0xff
    ldi r29, 0x21
    out 0x3d, r28
    out 0x3e, r29
    /* copy .data from flash to sram */
    ldi r26, lo8(_data_start)
    ldi r27, hi8(_data_start)
    ldi r30, lo8(_data_load)
    ldi r31, hi8(_data_load)
    ldi r24, lo8(_data_end)
    ldi r25, hi8(_data_end)
1:
    cp r26, r24
    cpc r27, r25
    brsh 2f
    lpm r0, Z+
    st X+, r0
    rjmp 1b
2:
    call kcore16_main
3:
    cli
    sleep
    rjmp 3b
