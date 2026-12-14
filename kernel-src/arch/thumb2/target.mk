CC = clang-15 --target=thumbv7m-unknown-none-eabi -mcpu=cortex-m3
LD = ld.lld-15
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-system-arm -M lm3s6965evb -nographic -semihosting -kernel
