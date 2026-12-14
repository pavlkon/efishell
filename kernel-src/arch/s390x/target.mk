CC = clang-15 --target=s390x-unknown-none-elf -march=z10
LD = s390x-linux-gnu-ld
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-s390x -M s390-ccw-virtio -nographic -no-reboot -kernel
