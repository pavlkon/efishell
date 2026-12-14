CC = clang-15 --target=mipsel-unknown-none-elf -mabi=32 -mno-abicalls -fno-pic
LD = ld.lld-15
CFLAGS = -G 0 -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-mipsel -M malta -nographic -no-reboot -kernel
