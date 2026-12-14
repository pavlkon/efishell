ENTRY(_start)
SECTIONS {
    . = 0x00100000;
    .text : { *(.text._start) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .got : { *(.got*) *(.toc*) }
    .bss : { *(.bss*) *(COMMON) }
    . = ALIGN(16);
    . += 0x8000;
    _stack_top = .;
}
