CC = sh4-linux-gnu-gcc
LD = sh4-linux-gnu-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-sh4 -M r2d -nographic -kernel
