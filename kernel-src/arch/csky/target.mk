CC = csky-abiv2-elf-gcc
LD = csky-abiv2-elf-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-cskyv2 -M virt -nographic -kernel
