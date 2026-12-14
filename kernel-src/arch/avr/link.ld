ENTRY(_start)
MEMORY {
    FLASH (rx)  : ORIGIN = 0x000000, LENGTH = 256K
    SRAM  (rwx) : ORIGIN = 0x800200, LENGTH = 8K
}
SECTIONS {
    .text : { *(.text._start) *(.text*) } > FLASH
    .data : {
        _data_start = .;
        *(.rodata*)
        *(.data*)
        _data_end = .;
    } > SRAM AT > FLASH
    _data_load = LOADADDR(.data);
    .bss : { *(.bss*) *(COMMON) } > SRAM
}
