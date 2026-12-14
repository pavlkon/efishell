CC = or1k-elf-gcc
LD = or1k-elf-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-or1k -M or1k-sim -nographic -kernel
