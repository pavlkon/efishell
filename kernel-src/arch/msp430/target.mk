CC = clang-15 --target=msp430-unknown-none-elf
LD = ld.lld-15
CFLAGS = -ffreestanding -fno-builtin -Os -Wall -Wextra
RUN = mspdebug sim
