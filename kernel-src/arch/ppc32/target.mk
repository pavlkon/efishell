CC = clang-15 --target=powerpc-unknown-none-elf
LD = ld.lld-15
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-ppc -M bamboo -nographic -kernel
