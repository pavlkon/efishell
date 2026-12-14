CC = clang-15 --target=powerpc64le-unknown-none-elf -mabi=elfv2
LD = ld.lld-15
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-ppc64le -M pseries -nographic -kernel
