CC = xtensa-lx106-elf-gcc -mtext-section-literals
LD = xtensa-lx106-elf-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra
RUN = qemu-system-xtensa -M sim -cpu dc232b -nographic -semihosting -kernel
