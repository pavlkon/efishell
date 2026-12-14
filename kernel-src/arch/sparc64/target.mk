CC = clang-15 --target=sparc64-unknown-none-elf -mcpu=ultrasparc
LD = sparc64-linux-gnu-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O1 -Wall -Wextra -Werror
RUN = qemu-system-sparc64 -M sun4u -nographic -kernel
