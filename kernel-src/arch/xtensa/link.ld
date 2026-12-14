ENTRY(_reset)
MEMORY {
    ROM (rx)  : ORIGIN = 0xfe000000, LENGTH = 0x00100000
    RAM (rwx) : ORIGIN = 0xd0001000, LENGTH = 0x00100000
}
SECTIONS {
    .reset : { *(.reset) } > ROM
    .text : { *(.text._start) *(.literal*) *(.text*) *(.rodata*) } > ROM
    .data : { *(.data*) } > RAM
    .bss : { *(.bss*) *(COMMON) } > RAM
    . = ALIGN(16);
    . += 0x4000;
    _stack_top = .;
}
