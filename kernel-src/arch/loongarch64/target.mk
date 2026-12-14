CC = loongarch64-linux-gnu-gcc
LD = loongarch64-linux-gnu-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-loongarch64 -M virt -nographic -kernel
