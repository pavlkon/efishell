ENTRY(_start)
/* tang nano 9k bsram budget: 44 KiB total (text + rodata + data + bss + 2 KiB stack) */
MEMORY {
    BSRAM (rwx) : ORIGIN = 0x80000000, LENGTH = 44K
}
SECTIONS {
    .text : { *(.text._start) *(.text*) } > BSRAM
    .rodata : { *(.rodata*) } > BSRAM
    .data : { *(.data*) } > BSRAM
    .bss : { *(.bss*) *(COMMON) } > BSRAM
    . = ALIGN(16);
    . += 0x800;
    _stack_top = .;
}
