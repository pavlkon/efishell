ENTRY(_start)
SECTIONS {
    . = 0x0000000000004000;
    .text : { *(.text._start) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) *(COMMON) }
    . = ALIGN(16);
    . += 0x8000;
    _stack_top = .;
}
