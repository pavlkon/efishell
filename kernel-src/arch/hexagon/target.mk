CC = clang-15 --target=hexagon-unknown-linux-musl -mv67
LD = ld.lld-15 -static -e _start
CFLAGS = -ffreestanding -fno-builtin -fno-stack-protector -O2 -Wall -Wextra -Werror
RUN = qemu-hexagon-static
