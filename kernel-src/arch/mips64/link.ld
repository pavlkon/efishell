ENTRY(_start)
SECTIONS {
    . = 0xffffffff80100000;
    .text : { *(.text._start) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) *(COMMON) }
    . = ALIGN(16);
    . += 0x4000;
    _stack_top = .;
}
