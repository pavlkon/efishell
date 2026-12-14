ENTRY(_start)
SECTIONS {
    . = 0x40080000;
    .text : { *(.text._start) *(.text*) }
    .rodata : ALIGN(16384) { *(.rodata*) }
    .data : ALIGN(16384) { *(.data*) }
    .bss : ALIGN(16384) { *(.bss*) *(COMMON) }
    . = ALIGN(16);
    . += 0x8000;
    _stack_top = .;
}
