# UEFI kernel, subsystem drivers, test OS and host RIEF compiler.
ARCH ?= x86_64
SRCROOT := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD ?= $(SRCROOT)build
PROFILE ?= normal
CLANG ?= $(shell command -v clang || command -v clang-15 || echo clang)
LLD ?= $(shell command -v ld.lld || command -v ld.lld-15 || echo ld.lld)
LLVM_SIZE ?= $(shell command -v llvm-size || command -v llvm-size-15 || echo llvm-size)

ifeq ($(filter $(ARCH),x86_64 x64 x64-windows),$(ARCH))

ifeq ($(PROFILE),tiny)
    PROFILE_CFLAGS = -DK_PROFILE=1 -Os -ffunction-sections
    PROFILE_LDFLAGS = -Wl,--gc-sections
    BUILD := $(SRCROOT)build/tiny
else ifeq ($(PROFILE),small)
    PROFILE_CFLAGS = -DK_PROFILE=2 -Os -ffunction-sections
    PROFILE_LDFLAGS = -Wl,--gc-sections
    BUILD := $(SRCROOT)build/small
else ifeq ($(PROFILE),medium)
    PROFILE_CFLAGS = -DK_PROFILE=3 -O2
    PROFILE_LDFLAGS =
    BUILD := $(SRCROOT)build/medium
else
    PROFILE_CFLAGS = -DK_PROFILE=4 -O2
    PROFILE_LDFLAGS =
endif
INCLUDE_DIR ?= /usr/include/efi
CROSS ?= x86_64-w64-mingw32
CC = $(CROSS)-gcc
HOSTCC ?= cc
CPPFLAGS += -I$(INCLUDE_DIR) -I$(INCLUDE_DIR)/x86_64 -I$(INCLUDE_DIR)/protocol
INCLUDES = -I$(SRCROOT)include -I$(SRCROOT)arch/x86_64/include
CFLAGS ?= $(PROFILE_CFLAGS)
CFLAGS += -std=gnu11 -ffreestanding -fno-builtin -fno-stack-protector -fno-stack-check \
          -fshort-wchar -Wall -Wextra -Werror
ARCH_CFLAGS = -mno-red-zone -mgeneral-regs-only
LDFLAGS += $(PROFILE_LDFLAGS) -nostdlib -Wl,-dll -Wl,--subsystem,10 -Wl,-e,efi_main
SOURCES = $(filter-out %.old.c %/kcore.c %/kcore16.c,$(sort $(wildcard $(SRCROOT)kernel/*.c $(SRCROOT)kernel/mm/*.c \
          $(SRCROOT)drivers/*/*.c $(SRCROOT)fs/*.c $(SRCROOT)arch/x86_64/*.c $(SRCROOT)os/*.c)))
ASSEMBLY = $(filter-out %.old.S,$(wildcard $(SRCROOT)arch/x86_64/*.S $(SRCROOT)os/arch/x86_64/*.S))
OBJECTS = $(patsubst $(SRCROOT)%.c,$(BUILD)/%.o,$(SOURCES)) \
          $(patsubst $(SRCROOT)%.S,$(BUILD)/%.o,$(ASSEMBLY))
TARGET = $(BUILD)/BOOTX64.EFI
all: $(TARGET) $(BUILD)/rief
$(BUILD)/%.o: $(SRCROOT)%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(INCLUDES) $(CFLAGS) $(ARCH_CFLAGS) -MMD -MP -c $< -o $@
$(BUILD)/%.o: $(SRCROOT)%.S
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(INCLUDES) $(ARCH_CFLAGS) -MMD -MP -c $< -o $@
$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) $^ -o $@
$(BUILD)/rief: $(SRCROOT)tools/rief.c
	@mkdir -p $(@D)
	$(HOSTCC) -std=c11 -O2 -Wall -Wextra -Werror $< -o $@
syntax:
	$(CC) $(CPPFLAGS) $(INCLUDES) $(CFLAGS) $(ARCH_CFLAGS) -fsyntax-only $(SOURCES)
	$(HOSTCC) -std=c11 -Wall -Wextra -Werror -fsyntax-only $(SRCROOT)tools/rief.c
image: $(TARGET)
	mkdir -p $(BUILD)/image/EFI/BOOT
	cp $(TARGET) $(BUILD)/image/EFI/BOOT/BOOTX64.EFI
OVMF_CODE ?= /usr/share/edk2/x64/OVMF_CODE.4m.fd
OVMF_VARS ?= /usr/share/edk2/x64/OVMF_VARS.4m.fd
$(BUILD)/OVMF_VARS.fd:
	@mkdir -p $(@D)
	cp $(OVMF_VARS) $@
run: image $(BUILD)/OVMF_VARS.fd
	qemu-system-x86_64 \
		-machine q35,i8042=off,accel=tcg -m 512M -vga std \
		-drive if=pflash,format=raw,readonly=on,file=$(OVMF_CODE) \
		-drive if=pflash,format=raw,file=$(BUILD)/OVMF_VARS.fd \
		-drive format=raw,file=fat:rw:$(BUILD)/image -serial mon:stdio -net none \
		-device nec-usb-xhci,id=xhci,msi=on,msix=on -device usb-kbd,bus=xhci.0
runps: image $(BUILD)/OVMF_VARS.fd
	qemu-system-x86_64 \
		-machine q35 -m 256M -vga std \
		-drive if=pflash,format=raw,readonly=on,file=$(OVMF_CODE) \
		-drive if=pflash,format=raw,file=$(BUILD)/OVMF_VARS.fd \
		-drive format=raw,file=fat:rw:$(BUILD)/image -serial mon:stdio -net none
clean:
	rm -rf $(BUILD)
-include $(OBJECTS:.o=.d)

else

all:
	@CLANG="$(CLANG)" LLD="$(LLD)" LLVM_SIZE="$(LLVM_SIZE)" \
		python3 $(SRCROOT)tools/build_arch.py --arch $(ARCH) --profile $(PROFILE)
run:
	@CLANG="$(CLANG)" LLD="$(LLD)" LLVM_SIZE="$(LLVM_SIZE)" \
		python3 $(SRCROOT)tools/build_arch.py --arch $(ARCH) --profile $(PROFILE) --run
clean:
	rm -rf $(SRCROOT)build/$(ARCH)

endif

list-arches:
	@python3 $(SRCROOT)tools/build_arch.py --list

list-targets: $(SRCROOT)build/rief
	@$(SRCROOT)build/rief --list-targets

verify-all: $(SRCROOT)build/BOOTX64.EFI $(SRCROOT)build/rief
	python3 $(SRCROOT)tools/verify_all.py

tiny:
	@$(MAKE) ARCH=x86_64 PROFILE=tiny all
	@mkdir -p $(SRCROOT)build/tiny
	$(CLANG) --target=riscv32-unknown-none-elf -march=rv32i -mabi=ilp32 -DK_PROFILE=1 -Os -ffreestanding -fno-builtin -fno-stack-protector -ffunction-sections -fdata-sections -I$(SRCROOT)include -c $(SRCROOT)arch/picorv32/start.S -o $(SRCROOT)build/tiny/picorv32_s.o
	$(CLANG) --target=riscv32-unknown-none-elf -march=rv32i -mabi=ilp32 -DK_PROFILE=1 -Os -ffreestanding -fno-builtin -fno-stack-protector -ffunction-sections -fdata-sections -I$(SRCROOT)include -c $(SRCROOT)arch/picorv32/arch.c -o $(SRCROOT)build/tiny/picorv32_a.o
	$(CLANG) --target=riscv32-unknown-none-elf -march=rv32i -mabi=ilp32 -DK_PROFILE=1 -Os -ffreestanding -fno-builtin -fno-stack-protector -ffunction-sections -fdata-sections -I$(SRCROOT)include -c $(SRCROOT)kernel/kcore.c -o $(SRCROOT)build/tiny/picorv32_k.o
	$(LLD) --gc-sections -T $(SRCROOT)arch/picorv32/link_tiny.ld $(SRCROOT)build/tiny/picorv32_s.o $(SRCROOT)build/tiny/picorv32_a.o $(SRCROOT)build/tiny/picorv32_k.o -o $(SRCROOT)build/tiny/picorv32-tiny.elf
	@$(LLVM_SIZE) $(SRCROOT)build/tiny/picorv32-tiny.elf

small:
	@$(MAKE) ARCH=x86_64 PROFILE=small all

medium:
	@$(MAKE) ARCH=x86_64 PROFILE=medium all

normal:
	@$(MAKE) ARCH=x86_64 PROFILE=normal all

profiles: tiny small medium normal

.PHONY: all syntax image run runps clean list-arches list-targets verify-all tiny small medium normal profiles
