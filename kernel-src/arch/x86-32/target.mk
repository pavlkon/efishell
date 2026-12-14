CC = clang-15 --target=i386-unknown-none-elf
LD = ld.lld-15
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-i386 -M pc -nographic -no-reboot -device isa-debug-exit,iobase=0xf4,iosize=0x04 -kernel
