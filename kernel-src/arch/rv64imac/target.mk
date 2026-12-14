CC = clang-15 --target=riscv64-unknown-none-elf -march=rv64imac -mabi=lp64
LD = ld.lld-15
CFLAGS = -mcmodel=medany -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-riscv64 -M virt -bios none -nographic -kernel
