CC = hppa-linux-gnu-gcc
LD = hppa-linux-gnu-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-hppa -nographic -kernel
