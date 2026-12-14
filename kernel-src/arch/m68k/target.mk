CC = clang-15 --target=m68k-unknown-none-elf -mcpu=M68040
LD = m68k-linux-gnu-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O0 -Wall -Wextra -Werror
RUN = qemu-system-m68k -M virt -nographic -kernel
