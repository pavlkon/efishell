CC = clang-15 --target=aarch64-unknown-none-elf -ffixed-x18
LD = ld.lld-15
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -mgeneral-regs-only -O2 -Wall -Wextra -Werror
RUN = qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel
