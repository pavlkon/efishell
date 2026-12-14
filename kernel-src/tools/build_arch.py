#!/usr/bin/env python3
import argparse
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def pick_tool(env_name, candidates):
    v = os.environ.get(env_name)
    if v:
        return v
    for c in candidates:
        if shutil.which(c):
            return c
    return candidates[0]


CLANG = pick_tool("CLANG", ["clang", "clang-15"])
LLD = pick_tool("LLD", ["ld.lld", "ld.lld-15"])
LLVM_SIZE = pick_tool("LLVM_SIZE", ["llvm-size", "llvm-size-15"])

PROFILES = {
    "tiny": (1, "-Os -ffunction-sections -fdata-sections", True),
    "small": (2, "-Os -ffunction-sections -fdata-sections", True),
    "medium": (3, "-O2", False),
    "normal": (4, "-O2", False),
}

SYS_TARGETS = {
    "x86-32": (f"{CLANG} --target=i386-unknown-none-elf", LLD, "qemu-system-i386 -M pc -nographic -no-reboot -kernel"),
    "arm64": (f"{CLANG} --target=aarch64-unknown-none-elf -mgeneral-regs-only", LLD, "qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel"),
    "arm64-windows": (f"{CLANG} --target=aarch64-unknown-none-elf -mgeneral-regs-only", LLD, "qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel"),
    "arm64-darwin": (f"{CLANG} --target=aarch64-unknown-none-elf -mgeneral-regs-only", LLD, "qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel"),
    "arm32": (f"{CLANG} --target=armv7a-unknown-none-eabihf -mcpu=cortex-a9", LLD, "qemu-system-arm -M versatilepb -cpu cortex-a9 -nographic -kernel"),
    "thumb2": (f"{CLANG} --target=thumbv7m-unknown-none-eabi -mcpu=cortex-m3", LLD, "qemu-system-arm -M lm3s6965evb -nographic -kernel"),
    "rv64gc": (f"{CLANG} --target=riscv64-unknown-none-elf -march=rv64gc -mabi=lp64d -mcmodel=medany", LLD, "qemu-system-riscv64 -M virt -bios none -nographic -kernel"),
    "rv64imac": (f"{CLANG} --target=riscv64-unknown-none-elf -march=rv64imac -mabi=lp64 -mcmodel=medany", LLD, "qemu-system-riscv64 -M virt -bios none -nographic -kernel"),
    "rv64im": (f"{CLANG} --target=riscv64-unknown-none-elf -march=rv64im -mabi=lp64 -mcmodel=medany", LLD, "qemu-system-riscv64 -M virt -bios none -nographic -kernel"),
    "rv64i": (f"{CLANG} --target=riscv64-unknown-none-elf -march=rv64i -mabi=lp64 -mcmodel=medany", LLD, "qemu-system-riscv64 -M virt -bios none -nographic -kernel"),
    "rv32gc": (f"{CLANG} --target=riscv32-unknown-none-elf -march=rv32gc -mabi=ilp32d", LLD, "qemu-system-riscv32 -M virt -bios none -nographic -kernel"),
    "rv32imac": (f"{CLANG} --target=riscv32-unknown-none-elf -march=rv32imac -mabi=ilp32", LLD, "qemu-system-riscv32 -M virt -bios none -nographic -kernel"),
    "rv32imc": (f"{CLANG} --target=riscv32-unknown-none-elf -march=rv32imc -mabi=ilp32", LLD, "qemu-system-riscv32 -M virt -bios none -nographic -kernel"),
    "rv32im": (f"{CLANG} --target=riscv32-unknown-none-elf -march=rv32im -mabi=ilp32", LLD, "qemu-system-riscv32 -M virt -bios none -nographic -kernel"),
    "rv32ic": (f"{CLANG} --target=riscv32-unknown-none-elf -march=rv32ic -mabi=ilp32", LLD, "qemu-system-riscv32 -M virt -bios none -nographic -kernel"),
    "rv32i": (f"{CLANG} --target=riscv32-unknown-none-elf -march=rv32i -mabi=ilp32", LLD, "qemu-system-riscv32 -M virt -bios none -nographic -kernel"),
    "rv32e": (f"{CLANG} --target=riscv32-unknown-none-elf -march=rv32i -mabi=ilp32 -ffixed-x16 -ffixed-x17 -ffixed-x18 -ffixed-x19 -ffixed-x20 -ffixed-x21 -ffixed-x22 -ffixed-x23 -ffixed-x24 -ffixed-x25 -ffixed-x26 -ffixed-x27 -ffixed-x28 -ffixed-x29 -ffixed-x30 -ffixed-x31", LLD, "qemu-system-riscv32 -M virt -bios none -nographic -kernel"),
    "picorv32": (f"{CLANG} --target=riscv32-unknown-none-elf -march=rv32i -mabi=ilp32", LLD, "qemu-system-riscv32 -M virt -bios none -nographic -kernel"),
    "picorv32im": (f"{CLANG} --target=riscv32-unknown-none-elf -march=rv32im -mabi=ilp32", LLD, "qemu-system-riscv32 -M virt -bios none -nographic -kernel"),
    "mips64el": (f"{CLANG} --target=mips64el-unknown-none-elf -mabi=64 -msoft-float -mno-abicalls -fno-pic -G 0", LLD, "qemu-system-mips64el -M malta -cpu 5KEc -nographic -kernel"),
    "mips64": (f"{CLANG} --target=mips64-unknown-none-elf -mabi=64 -msoft-float -mno-abicalls -fno-pic -G 0", LLD, "qemu-system-mips64 -M malta -cpu 5KEc -nographic -kernel"),
    "mips32el": (f"{CLANG} --target=mipsel-unknown-none-elf -mabi=32 -msoft-float -mno-abicalls -fno-pic -G 0", LLD, "qemu-system-mipsel -M malta -nographic -kernel"),
    "mips32": (f"{CLANG} --target=mips-unknown-none-elf -mabi=32 -msoft-float -mno-abicalls -fno-pic -G 0 -mllvm -mips-ssection-threshold=0", LLD, "qemu-system-mips -M malta -nographic -kernel"),
    "ppc32": (f"{CLANG} --target=powerpc-unknown-none-elf", LLD, "qemu-system-ppc -M bamboo -nographic -kernel"),
    "sparc32": (f"{CLANG} --target=sparc-unknown-none-elf -mcpu=leon3", "sparc64-linux-gnu-ld -m elf32_sparc", "qemu-system-sparc -M leon3_generic -nographic -kernel"),
    "m68k": (f"{CLANG} --target=m68k-unknown-none-elf -mcpu=M68040 -O0", "m68k-linux-gnu-ld", "qemu-system-m68k -M virt -nographic -kernel"),
    "xtensa": ("xtensa-lx106-elf-gcc -mtext-section-literals", "xtensa-lx106-elf-ld", "qemu-system-xtensa -M sim -cpu dc232b -nographic -monitor none -semihosting -kernel"),
    "loongarch64": ("loongarch64-linux-gnu-gcc -mcmodel=normal", "loongarch64-linux-gnu-ld", "qemu-system-loongarch64 -M virt -nographic -kernel"),
    "sh4": ("sh4-linux-gnu-gcc", "sh4-linux-gnu-ld", "qemu-system-sh4 -M r2d -nographic -kernel"),
    "alpha": ("alpha-linux-gnu-gcc", "alpha-linux-gnu-ld", "qemu-system-alpha -M clipper -nographic -kernel"),
    "hppa": ("hppa-linux-gnu-gcc", "hppa-linux-gnu-ld", "qemu-system-hppa -nographic -kernel"),
    "or1k": ("or1k-elf-gcc", "or1k-elf-ld", "qemu-system-or1k -M or1k-sim -nographic -kernel"),
    "csky": ("csky-abiv2-elf-gcc", "csky-abiv2-elf-ld", "qemu-system-cskyv2 -M smartl -nographic -kernel"),
}

USER_TARGETS = {
    "ppc64": (f"{CLANG} --target=powerpc64-unknown-linux-gnu -mabi=elfv2", f"{LLD} -static -e _start", "arch/ppc64/start_user.S", "qemu-ppc64-static"),
    "ppc64le": (f"{CLANG} --target=powerpc64le-unknown-linux-gnu -mabi=elfv2", f"{LLD} -static -e _start", "arch/ppc64le/start_user.S", "qemu-ppc64le-static"),
    "s390x": (f"{CLANG} --target=s390x-unknown-linux-gnu -march=z10", "s390x-linux-gnu-ld -static -e _start", "arch/s390x/start_user.S", "qemu-s390x-static"),
    "sparc64": (f"{CLANG} --target=sparc64-unknown-linux-gnu -mcpu=ultrasparc", "sparc64-linux-gnu-ld -m elf64_sparc -static -e _start", "arch/sparc64/start_user.S", "qemu-sparc64-static"),
    "hexagon": (f"{CLANG} --target=hexagon-unknown-linux-musl -mv67", f"{LLD} -static -e _start", "arch/hexagon/start.S", "qemu-hexagon-static"),
}

TINY16_TARGETS = ["avr", "6502", "msp430", "z80", "8051"]
ALL_ARCHES = sorted(["x86_64", "x64", "x64-windows"] + list(SYS_TARGETS) + list(USER_TARGETS) + TINY16_TARGETS)


def sh(cmd):
    print(cmd, flush=True)
    rc = subprocess.call(cmd, shell=True)
    if rc != 0:
        sys.exit(rc)


def out_dir(arch, profile):
    return os.path.join("build", arch) if profile == "normal" else os.path.join("build", arch, profile)


def build_sys(arch, profile):
    cc, ld, run_cmd = SYS_TARGETS[arch]
    pid, pflags, gc = PROFILES[profile]
    if arch == "m68k":
        pflags = ""
    b = out_dir(arch, profile)
    os.makedirs(b, exist_ok=True)
    lds = f"arch/{arch}/link_tiny.ld" if (profile == "tiny" and os.path.exists(f"arch/{arch}/link_tiny.ld")) else f"arch/{arch}/link.ld"
    cflags = f"-DK_PROFILE={pid} {pflags} -ffreestanding -fno-builtin -fno-stack-protector -Iinclude"
    ldflags = "--gc-sections " if gc and "lld" in ld else ""
    sh(f"{cc} {cflags} -c arch/{arch}/start.S -o {b}/start.o")
    sh(f"{cc} {cflags} -c arch/{arch}/arch.c -o {b}/arch.o")
    sh(f"{cc} {cflags} -c kernel/kcore.c -o {b}/kcore.o")
    out = f"{b}/kernel.elf"
    sh(f"{ld} {ldflags}-T {lds} {b}/start.o {b}/arch.o {b}/kcore.o -o {out}")
    if shutil.which(LLVM_SIZE):
        subprocess.call(f"{LLVM_SIZE} {out}", shell=True)
    return out, f"{run_cmd} {out}"


def build_user(arch, profile):
    cc, ld, start_s, qcmd = USER_TARGETS[arch]
    pid, pflags, _ = PROFILES[profile]
    b = out_dir(arch, profile)
    os.makedirs(b, exist_ok=True)
    cflags = f"-DKCORE_LINUX_USER -DK_PROFILE={pid} {pflags} -ffreestanding -fno-builtin -fno-stack-protector -Iinclude"
    sh(f"{cc} {cflags} -c {start_s} -o {b}/start.o")
    sh(f"{cc} {cflags} -c arch/{arch}/arch.c -o {b}/arch.o")
    sh(f"{cc} {cflags} -c kernel/kcore.c -o {b}/kcore.o")
    out = f"{b}/kernel.elf"
    sh(f"{ld} {b}/start.o {b}/arch.o {b}/kcore.o -o {out}")
    return out, f"{qcmd} {out}"


def build_16bit(arch, profile):
    b = out_dir(arch, profile)
    os.makedirs(b, exist_ok=True)
    if arch == "avr":
        out = f"{b}/kernel.elf"
        sh(f"avr-gcc -mmcu=atmega2560 -ffreestanding -nostdlib -Os -T arch/avr/link.ld arch/avr/start.S arch/avr/arch.c kernel/kcore16.c -o {out}")
        return out, f"qemu-system-avr -M mega2560 -nographic -bios {out}"
    if arch == "6502":
        out = f"{b}/kernel.bin"
        sh(f"cl65 -t sim6502 -O arch/6502/arch.c kernel/kcore16.c -o {out}")
        return out, f"sim65 {out}"
    if arch == "msp430":
        out = f"{b}/kernel.elf"
        sh(f"{CLANG} --target=msp430-unknown-none-elf -ffreestanding -fno-builtin -Os -c arch/msp430/start.S -o {b}/start.o")
        sh(f"{CLANG} --target=msp430-unknown-none-elf -ffreestanding -fno-builtin -Os -c arch/msp430/arch.c -o {b}/arch.o")
        sh(f"{CLANG} --target=msp430-unknown-none-elf -ffreestanding -fno-builtin -Os -c kernel/kcore16.c -o {b}/kcore16.o")
        sh(f"{LLD} -T arch/msp430/link.ld {b}/start.o {b}/arch.o {b}/kcore16.o -o {out}")
        return out, f"mspdebug sim 'prog {out}' 'reset' 'step 3000' 'md 0x0200 128'"
    if arch == "z80":
        out = f"{b}/kernel.ihx"
        sh(f"sdcc -mz80 --opt-code-size -c arch/z80/arch.c -o {b}/arch.rel")
        sh(f"sdcc -mz80 --opt-code-size -c kernel/kcore16.c -o {b}/kcore16.rel")
        sh(f"sdcc -mz80 {b}/arch.rel {b}/kcore16.rel -o {out}")
        return out, f"sz80 -e 'step 50000' -e 'dch 0xc000 0xc06f' -e 'q' {out}"
    if arch == "8051":
        out = f"{b}/kernel.ihx"
        sh(f"sdcc -mmcs51 --model-large -c arch/8051/arch.c -o {b}/arch.rel")
        sh(f"sdcc -mmcs51 --model-large -c kernel/kcore16.c -o {b}/kcore16.rel")
        sh(f"sdcc -mmcs51 --model-large {b}/arch.rel {b}/kcore16.rel -o {out}")
        return out, f"s51 -e 'step 50000' -e 'dx 0x0200 0x026f' -e 'q' {out}"
    sys.exit(f"unsupported arch: {arch}")


def main():
    os.chdir(ROOT)
    ap = argparse.ArgumentParser()
    ap.add_argument("--arch")
    ap.add_argument("--profile", default="normal", choices=list(PROFILES))
    ap.add_argument("--run", action="store_true")
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args()

    if args.list:
        for a in ALL_ARCHES:
            print(a)
        return 0
    if not args.arch:
        ap.error("--arch is required")

    arch = args.arch
    if arch in SYS_TARGETS:
        _, run_cmd = build_sys(arch, args.profile)
    elif arch in USER_TARGETS:
        _, run_cmd = build_user(arch, args.profile)
    elif arch in TINY16_TARGETS:
        _, run_cmd = build_16bit(arch, args.profile)
    else:
        sys.stderr.write(f"unknown ARCH={arch}; run `make list-arches`\n")
        return 1

    if args.run:
        sh(run_cmd)
    return 0


if __name__ == "__main__":
    sys.exit(main())
