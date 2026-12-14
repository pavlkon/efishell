ENTRY(_start)
SECTIONS {
    . = 0xfffffc0000310000;
    .text : { *(.text._start) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) *(COMMON) }
    . = ALIGN(16);
    . += 0x8000;
    _stack_top = .;
}
