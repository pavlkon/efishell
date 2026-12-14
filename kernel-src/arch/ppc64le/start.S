.section .text._start
.global _start
_start:
    /* spapr enters in big-endian; switch msr.le=1 before le code */
    .long 0x05000048 /* bl .+4 */
    .long 0xa602687c /* mflr 3 */
    .long 0x1c006338 /* addi 3, 3, 28 */
    .long 0xa6037a7c /* mtsrr0 3 */
    .long 0xa600607c /* mfmsr 3 */
    .long 0x01006360 /* ori 3, 3, 1 */
    .long 0xa6037b7c /* mtsrr1 3 */
    .long 0x2400004c /* rfid */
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
