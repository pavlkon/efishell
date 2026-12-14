CC = clang-15 --target=mips64-unknown-none-elf -mabi=64 -mno-abicalls -fno-pic -G 0
LD = ld.lld-15
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-mips64 -M malta -cpu 5KEc -nographic -no-reboot -kernel
