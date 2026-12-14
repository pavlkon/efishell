CC = clang-15 --target=sparc-unknown-none-elf -mcpu=v8
LD = sparc64-linux-gnu-ld -m elf32_sparc
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O0 -Wall -Wextra -Werror
RUN = qemu-system-sparc -M leon3_generic -nographic -no-reboot -kernel
