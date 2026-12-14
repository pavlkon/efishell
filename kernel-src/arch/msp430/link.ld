ENTRY(_start)
MEMORY {
    RAM (rwx) : ORIGIN = 0x0300, LENGTH = 0x0500
    ROM (rx)  : ORIGIN = 0xc000, LENGTH = 0x3ffe
    VEC (rx)  : ORIGIN = 0xfffe, LENGTH = 0x0002
}
SECTIONS {
    .text : { *(.text._start) *(.text*) *(.rodata*) } > ROM
    .data : { *(.data*) } > RAM AT > ROM
    .bss  : { *(.bss*) *(COMMON) } > RAM
    _stack_top = 0x0800;
    .vectors : { *(.vectors) } > VEC
}
