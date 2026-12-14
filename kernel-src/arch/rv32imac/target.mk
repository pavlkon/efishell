CC = clang-15 --target=riscv32-unknown-none-elf -march=rv32imac -mabi=ilp32
LD = ld.lld-15
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-riscv32 -M virt -bios none -nographic -kernel
