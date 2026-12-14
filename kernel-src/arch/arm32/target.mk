CC = clang-15 --target=armv7-unknown-none-eabihf -mcpu=cortex-a15
LD = ld.lld-15
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-arm -M versatilepb -cpu cortex-a15 -nographic -semihosting -kernel
