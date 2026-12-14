CC = avr-gcc -mmcu=atmega2560
CFLAGS = -Os -Wall -Wextra
RUN = qemu-system-avr -M mega2560 -nographic -bios
