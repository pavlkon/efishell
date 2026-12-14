CC = alpha-linux-gnu-gcc
LD = alpha-linux-gnu-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-alpha -M clipper -nographic -kernel
