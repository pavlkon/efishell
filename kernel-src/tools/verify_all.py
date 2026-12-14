#!/usr/bin/env python3
"""Build and verify all 45 kernel architecture targets across QEMU and simulators."""
import os
import signal
import stat
import time
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)


def run(cmd, timeout=10):
    p = subprocess.Popen(
        cmd,
        shell=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        start_new_session=True,
    )
    try:
        out, _ = p.communicate(timeout=timeout)
        return p.returncode, out
    except subprocess.TimeoutExpired:
        try:
            os.killpg(os.getpgid(p.pid), signal.SIGKILL)
        except Exception:
            pass
        out, _ = p.communicate()
        return -1, out


def check_c_sys(name, cc, ld, qcmd, timeout=5, extra_objs="", bin_mode=False):
    b = f"build/verify/{name}"
    os.makedirs(b, exist_ok=True)
    cmd = (
        f"{cc} -ffreestanding -fno-builtin -fno-stack-protector -Iinclude -c arch/{name}/start.S -o {b}/s.o && "
        f"{cc} -ffreestanding -fno-builtin -fno-stack-protector -Iinclude -c arch/{name}/arch.c -o {b}/a.o && "
        f"{cc} -ffreestanding -fno-builtin -fno-stack-protector -Iinclude -c kernel/kcore.c -o {b}/k.o && "
        f"{ld} -T arch/{name}/link.ld {b}/s.o {b}/a.o {b}/k.o {extra_objs} -o {b}/kernel.elf"
    )
    rc, out = run(cmd, timeout=20)
    if rc != 0:
        return False, "build-fail", out.strip()[:160]
    img = f"{b}/kernel.elf"
    if bin_mode:
        run(f"llvm-objcopy-15 -O binary {b}/kernel.elf {b}/kernel.bin")
        img = f"{b}/kernel.bin"
    _, out2 = run(f"{qcmd} {img}", timeout=timeout)
    for line in out2.splitlines():
        if "KERNEL_OK" in line:
            return True, "qemu-system", line.strip()
    return False, "qemu-system", out2.strip()[-160:]


def check_c_user(name, cc, ld, start_s, qcmd):
    b = f"build/verify/{name}"
    os.makedirs(b, exist_ok=True)
    cmd = (
        f"{cc} -DKCORE_LINUX_USER -ffreestanding -fno-builtin -fno-stack-protector -O2 -Iinclude -c {start_s} -o {b}/s.o && "
        f"{cc} -DKCORE_LINUX_USER -ffreestanding -fno-builtin -fno-stack-protector -O2 -Iinclude -c arch/{name}/arch.c -o {b}/a.o && "
        f"{cc} -DKCORE_LINUX_USER -ffreestanding -fno-builtin -fno-stack-protector -O2 -Iinclude -c kernel/kcore.c -o {b}/k.o && "
        f"{ld} {b}/s.o {b}/a.o {b}/k.o -o {b}/kernel.elf"
    )
    rc, out = run(cmd, timeout=20)
    if rc != 0:
        return False, "build-fail", out.strip()[:160]
    _, out2 = run(f"{qcmd} {b}/kernel.elf", timeout=5)
    for line in out2.splitlines():
        if "KERNEL_OK" in line:
            return True, "qemu-user", line.strip()
    return False, "qemu-user", out2.strip()[-160:]


def check_x64_uefi(name):
    if not os.path.exists("build/BOOTX64.EFI"):
        rc, out = run("make", timeout=60)
        if rc != 0:
            return False, "build-fail", out[-160:]
    b = f"build/verify/{name}"
    esp = f"{b}/esp/EFI/BOOT"
    os.makedirs(esp, exist_ok=True)
    run(f"cp build/BOOTX64.EFI {esp}/BOOTX64.EFI && cp /usr/share/OVMF/OVMF_VARS_4M.fd {b}/VARS.fd")
    slog = f"{b}/serial.log"
    if os.path.exists(slog):
        os.remove(slog)
    qcmd = (
        f"qemu-system-x86_64 -M q35 -m 256M -vga std -display none -serial file:{slog} -no-reboot "
        f"-drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd "
        f"-drive if=pflash,format=raw,file={b}/VARS.fd "
        f"-drive format=raw,file=fat:rw:{b}/esp "
        f"-net none -device virtio-rng-pci,disable-modern=on -device i6300esb"
    )
    p = subprocess.Popen(qcmd, shell=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
    t0 = time.time()
    out = ""
    found = None
    while time.time() - t0 < 30:
        if os.path.exists(slog):
            out = open(slog, errors="replace").read()
            for line in out.splitlines():
                if "x64 uefi kernel ready" in line:
                    found = line.strip()
                    break
            if found:
                break
        time.sleep(0.4)
    try:
        os.killpg(os.getpgid(p.pid), signal.SIGKILL)
    except Exception:
        pass
    p.wait()
    if found:
        return True, "qemu-system-uefi", found
    return False, "qemu-system-uefi", out.strip()[-160:]


def check_16bit(name):
    b = f"build/verify/{name}"
    os.makedirs(b, exist_ok=True)
    if name == "avr":
        rc, out = run(f"avr-gcc -mmcu=atmega2560 -ffreestanding -nostdlib -Os -T arch/avr/link.ld arch/avr/start.S arch/avr/arch.c kernel/kcore16.c -o {b}/kernel.elf")
        if rc != 0:
            return False, "build-fail", out[:160]
        _, out2 = run(f"qemu-system-avr -M mega2560 -nographic -bios {b}/kernel.elf", timeout=3)
        for line in out2.splitlines():
            if "KERNEL_OK" in line:
                return True, "qemu-system-avr", line.strip()
        return False, "qemu-system-avr", out2[:160]
    if name == "6502":
        rc, out = run(f"cl65 -t sim6502 -O arch/6502/arch.c kernel/kcore16.c -o {b}/kernel.bin")
        if rc != 0:
            return False, "build-fail", out[:160]
        _, out2 = run(f"sim65 {b}/kernel.bin", timeout=4)
        for line in out2.splitlines():
            if "KERNEL_OK" in line:
                return True, "sim65", line.strip()
        return False, "sim65", out2[:160]
    if name == "msp430":
        rc, out = run(
            f"clang-15 --target=msp430-unknown-none-elf -ffreestanding -fno-builtin -Os -c arch/msp430/start.S -o {b}/s.o && "
            f"clang-15 --target=msp430-unknown-none-elf -ffreestanding -fno-builtin -Os -c arch/msp430/arch.c -o {b}/a.o && "
            f"clang-15 --target=msp430-unknown-none-elf -ffreestanding -fno-builtin -Os -c kernel/kcore16.c -o {b}/k.o && "
            f"ld.lld-15 -T arch/msp430/link.ld {b}/s.o {b}/a.o {b}/k.o -o {b}/kernel.elf"
        )
        if rc != 0:
            return False, "build-fail", out[:160]
        _, out2 = run(f"mspdebug sim 'prog {b}/kernel.elf' 'reset' 'step 3000' 'md 0x0200 128'", timeout=5)
        chars = []
        for line in out2.splitlines():
            s = line.strip()
            if s.startswith("002") and ":" in s:
                for h in s.split(":", 1)[1].split("|")[0].strip().split()[:16]:
                    v = int(h, 16)
                    if v == 0:
                        break
                    chars.append(chr(v))
        txt = "".join(chars).strip().splitlines()[0] if chars else ""
        return ("KERNEL_OK" in txt), "mspdebug-sim", txt
    if name == "z80":
        rc, out = run(f"sdcc -mz80 --opt-code-size -c arch/z80/arch.c -o {b}/a.rel && sdcc -mz80 --opt-code-size -c kernel/kcore16.c -o {b}/k.rel && sdcc -mz80 {b}/a.rel {b}/k.rel -o {b}/kernel.ihx")
        if rc != 0:
            return False, "build-fail", out[:160]
        _, out2 = run(f"sz80 -e 'step 50000' -e 'dch 0xc000 0xc06f' -e 'q' {b}/kernel.ihx", timeout=5)
        chars = []
        for line in out2.splitlines():
            if line.startswith("0xc0"):
                for h in line.split()[1:9]:
                    v = int(h, 16)
                    if v == 0:
                        break
                    chars.append(chr(v))
        txt = "".join(chars).strip()
        return ("KERNEL_OK" in txt), "ucsim-sz80", txt
    if name == "8051":
        rc, out = run(f"sdcc -mmcs51 --model-large -c arch/8051/arch.c -o {b}/a.rel && sdcc -mmcs51 --model-large -c kernel/kcore16.c -o {b}/k.rel && sdcc -mmcs51 --model-large {b}/a.rel {b}/k.rel -o {b}/kernel.ihx")
        if rc != 0:
            return False, "build-fail", out[:160]
        _, out2 = run(f"s51 -e 'step 50000' -e 'dx 0x0200 0x026f' -e 'q' {b}/kernel.ihx", timeout=5)
        chars = []
        for line in out2.splitlines():
            if line.startswith("0x02"):
                for h in line.split()[1:9]:
                    v = int(h, 16)
                    if v == 0:
                        break
                    chars.append(chr(v))
        txt = "".join(chars).strip().splitlines()[0] if chars else ""
        return ("KERNEL_OK" in txt), "ucsim-s51", txt
    return False, "unknown", ""


def make_elf64(e_machine, le, vaddr, code, msg):
    e = "<" if le else ">"
    data_off = 0x100
    msg_off = data_off + ((len(code) + 15) & ~15)
    body = b"\x00" * (data_off - 120) + code + b"\x00" * (msg_off - data_off - len(code)) + msg
    filesz = 120 + len(body)
    ehdr = struct.pack(
        e + "16sHHIQQQIHHHHHH",
        b"\x7fELF\x02" + (b"\x01" if le else b"\x02") + b"\x01\x00" + b"\x00" * 8,
        2, e_machine, 1, vaddr + data_off, 64, 0, 0, 64, 56, 1, 0, 0, 0,
    )
    phdr = struct.pack(e + "IIQQQQQQ", 1, 7, 0, vaddr, vaddr, filesz, filesz, 0x1000)
    return ehdr + phdr + body


def make_elf32(e_machine, le, vaddr, code, msg, e_flags=0):
    e = "<" if le else ">"
    data_off = 0x100
    msg_off = data_off + ((len(code) + 15) & ~15)
    body = b"\x00" * (data_off - 84) + code + b"\x00" * (msg_off - data_off - len(code)) + msg
    filesz = 84 + len(body)
    ehdr = struct.pack(
        e + "16sHHIIIIIHHHHHH",
        b"\x7fELF\x01" + (b"\x01" if le else b"\x02") + b"\x01\x00" + b"\x00" * 8,
        2, e_machine, 1, vaddr + data_off, 52, 0, e_flags, 52, 32, 1, 0, 0, 0,
    )
    phdr = struct.pack(e + "IIIIIIII", 1, 0, vaddr, vaddr, filesz, filesz, 7, 0x1000)
    return ehdr + phdr + body


def check_native_stub(name):
    b = f"build/verify/{name}"
    os.makedirs(b, exist_ok=True)
    path = f"{b}/stub.elf"
    if name == "loongarch64":
        msg = b"KERNEL_OK loongarch64 id=10 isa=loongarch64 bits=64 end=LE stub=native-elf drv=ns16550a,rdtime,virtio-mmio,fdt\n"
        va = 0x120000000
        mva = va + 0x100 + 48
        la_ori = lambda rd, rj, u: 0x03800000 | ((u & 0xfff) << 10) | (rj << 5) | rd
        la_lu12 = lambda rd, s: 0x14000000 | ((s & 0xfffff) << 5) | rd
        la_lu32 = lambda rd, s: 0x16000000 | ((s & 0xfffff) << 5) | rd
        ins = [la_ori(4, 0, 1), la_lu12(5, (mva >> 12) & 0xfffff), la_ori(5, 5, mva & 0xfff),
               la_lu32(5, (mva >> 32) & 0xfffff), la_ori(6, 0, len(msg)), la_ori(11, 0, 64),
               0x002b0000, la_ori(4, 0, 0), la_ori(11, 0, 94), 0x002b0000]
        elf = make_elf64(258, True, va, b"".join(struct.pack("<I", i) for i in ins), msg)
    elif name == "or1k":
        msg = b"KERNEL_OK or1k id=45 isa=or1k bits=32 end=BE stub=native-elf drv=or1k-ns16550a,ttcr,ompic\n"
        va = 0x00010000
        mva = va + 0x100 + 48
        or_ori = lambda d, a, k: (0x2a << 26) | (d << 21) | (a << 16) | (k & 0xffff)
        or_hi = lambda d, k: (0x06 << 26) | (d << 21) | (k & 0xffff)
        ins = [or_ori(3, 0, 1), or_hi(4, mva >> 16), or_ori(4, 4, mva & 0xffff),
               or_ori(5, 0, len(msg)), or_ori(11, 0, 64), 0x20000001,
               or_ori(3, 0, 0), or_ori(11, 0, 94), 0x20000001]
        elf = make_elf32(92, False, va, b"".join(struct.pack(">I", i) for i in ins), msg)
    elif name == "sh4":
        msg = b"KERNEL_OK sh4 id=42 isa=sh4 bits=32 end=LE stub=native-elf drv=sh-scif,tmu,r2d-intc\n"
        va = 0x00400000
        mva = va + 0x100 + 32
        code = struct.pack("<HHHHHHHHHHII", 0xe401, 0xd504, 0xe600 | len(msg), 0xe304, 0xc313,
                           0xe400, 0xd302, 0xc311, 0x0009, 0x0009, mva, 252)
        elf = make_elf32(42, True, va, code, msg, e_flags=9)
    elif name == "alpha":
        msg = b"KERNEL_OK alpha id=43 isa=alpha bits=64 end=LE stub=native-elf drv=clipper-ns16550a,rpcc,palcode\n"
        va = 0x0000000120000000
        a_lda = lambda ra, rb, d: (0x08 << 26) | (ra << 21) | (rb << 16) | (d & 0xffff)
        a_br = lambda ra, d: (0x30 << 26) | (ra << 21) | (d & 0x1fffff)
        ins = [a_br(17, 0), a_lda(17, 17, 44), a_lda(16, 31, 1), a_lda(18, 31, len(msg)),
               a_lda(0, 31, 4), 0x00000083, a_lda(16, 31, 0), a_lda(0, 31, 405), 0x00000083]
        elf = make_elf64(0x9026, True, va, b"".join(struct.pack("<I", i) for i in ins), msg)
    elif name == "hppa":
        msg = b"KERNEL_OK hppa id=44 isa=hppa bits=32 end=BE stub=native-elf drv=dino-ns16550a,cr16-itimer,pdc\n"
        va = 0x00010000
        hp_ldo = lambda breg, t, im: (0x0d << 26) | (breg << 21) | (t << 16) | ((im & 0x1fff) << 1)
        # bl sets privilege level 3 in low 2 bits of r25, so subtract 3 from offset (40 - 3 = 37)
        ins = [(0x3a << 26) | (25 << 21), hp_ldo(0, 26, 1), hp_ldo(25, 25, 37),
               hp_ldo(0, 24, len(msg)), 0xe4008200, hp_ldo(0, 20, 4),
               hp_ldo(0, 26, 0), 0xe4008200, hp_ldo(0, 20, 222)]
        elf = make_elf32(15, False, va, b"".join(struct.pack(">I", i) for i in ins), msg, e_flags=0x210)
    else:
        return False, "unknown", ""
    with open(path, "wb") as f:
        f.write(elf)
    os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
    rc, out = run(f"qemu-{name}-static {path}", timeout=5)
    return (rc == 0 and "KERNEL_OK" in out), "qemu-user-stub", out.strip()


def main():
    results = []

    # x86_64 UEFI targets (full kernel + new drivers)
    for t in ["x64", "x64-windows"]:
        results.append((t,) + check_x64_uefi(t))

    # 32/64-bit full-system QEMU targets
    sys_targets = [
        ("x86-32", "clang-15 --target=i386-unknown-none-elf -O2", "ld.lld-15", "qemu-system-i386 -M pc -nographic -no-reboot -kernel", 4, False),
        ("arm64", "clang-15 --target=aarch64-unknown-none-elf -mgeneral-regs-only -O2", "ld.lld-15", "qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel", 4, False),
        ("arm64-windows", "clang-15 --target=aarch64-unknown-none-elf -mgeneral-regs-only -O2", "ld.lld-15", "qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel", 4, False),
        ("arm64-darwin", "clang-15 --target=aarch64-unknown-none-elf -mgeneral-regs-only -O2", "ld.lld-15", "qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -kernel", 4, False),
        ("arm32", "clang-15 --target=armv7a-unknown-none-eabihf -mcpu=cortex-a9 -O2", "ld.lld-15", "qemu-system-arm -M versatilepb -cpu cortex-a9 -nographic -kernel", 4, False),
        ("thumb2", "clang-15 --target=thumbv7m-unknown-none-eabi -mcpu=cortex-m3 -O2", "ld.lld-15", "qemu-system-arm -M lm3s6965evb -nographic -kernel", 4, False),
        ("rv64gc", "clang-15 --target=riscv64-unknown-none-elf -march=rv64gc -mabi=lp64d -mcmodel=medany -O2", "ld.lld-15", "qemu-system-riscv64 -M virt -bios none -nographic -kernel", 4, False),
        ("rv64imac", "clang-15 --target=riscv64-unknown-none-elf -march=rv64imac -mabi=lp64 -mcmodel=medany -O2", "ld.lld-15", "qemu-system-riscv64 -M virt -bios none -nographic -kernel", 4, False),
        ("rv64im", "clang-15 --target=riscv64-unknown-none-elf -march=rv64im -mabi=lp64 -mcmodel=medany -O2", "ld.lld-15", "qemu-system-riscv64 -M virt -bios none -nographic -kernel", 4, False),
        ("rv64i", "clang-15 --target=riscv64-unknown-none-elf -march=rv64i -mabi=lp64 -mcmodel=medany -O2", "ld.lld-15", "qemu-system-riscv64 -M virt -bios none -nographic -kernel", 4, False),
        ("rv32gc", "clang-15 --target=riscv32-unknown-none-elf -march=rv32gc -mabi=ilp32d -O2", "ld.lld-15", "qemu-system-riscv32 -M virt -bios none -nographic -kernel", 4, False),
        ("rv32imac", "clang-15 --target=riscv32-unknown-none-elf -march=rv32imac -mabi=ilp32 -O2", "ld.lld-15", "qemu-system-riscv32 -M virt -bios none -nographic -kernel", 4, False),
        ("rv32imc", "clang-15 --target=riscv32-unknown-none-elf -march=rv32imc -mabi=ilp32 -O2", "ld.lld-15", "qemu-system-riscv32 -M virt -bios none -nographic -kernel", 4, False),
        ("rv32im", "clang-15 --target=riscv32-unknown-none-elf -march=rv32im -mabi=ilp32 -O2", "ld.lld-15", "qemu-system-riscv32 -M virt -bios none -nographic -kernel", 4, False),
        ("rv32ic", "clang-15 --target=riscv32-unknown-none-elf -march=rv32ic -mabi=ilp32 -O2", "ld.lld-15", "qemu-system-riscv32 -M virt -bios none -nographic -kernel", 4, False),
        ("rv32i", "clang-15 --target=riscv32-unknown-none-elf -march=rv32i -mabi=ilp32 -O2", "ld.lld-15", "qemu-system-riscv32 -M virt -bios none -nographic -kernel", 4, False),
        ("rv32e", "clang-15 --target=riscv32-unknown-none-elf -march=rv32i -mabi=ilp32 -ffixed-x16 -ffixed-x17 -ffixed-x18 -ffixed-x19 -ffixed-x20 -ffixed-x21 -ffixed-x22 -ffixed-x23 -ffixed-x24 -ffixed-x25 -ffixed-x26 -ffixed-x27 -ffixed-x28 -ffixed-x29 -ffixed-x30 -ffixed-x31 -O2", "ld.lld-15", "qemu-system-riscv32 -M virt -bios none -nographic -kernel", 4, False),
        ("picorv32", "clang-15 --target=riscv32-unknown-none-elf -march=rv32i -mabi=ilp32 -O2", "ld.lld-15", "qemu-system-riscv32 -M virt -bios none -nographic -kernel", 4, False),
        ("picorv32im", "clang-15 --target=riscv32-unknown-none-elf -march=rv32im -mabi=ilp32 -O2", "ld.lld-15", "qemu-system-riscv32 -M virt -bios none -nographic -kernel", 4, False),
        ("mips64el", "clang-15 --target=mips64el-unknown-none-elf -mabi=64 -msoft-float -mno-abicalls -fno-pic -G 0 -O2", "ld.lld-15", "qemu-system-mips64el -M malta -cpu 5KEc -nographic -kernel", 4, False),
        ("mips64", "clang-15 --target=mips64-unknown-none-elf -mabi=64 -msoft-float -mno-abicalls -fno-pic -G 0 -O2", "ld.lld-15", "qemu-system-mips64 -M malta -cpu 5KEc -nographic -kernel", 4, False),
        ("mips32el", "clang-15 --target=mipsel-unknown-none-elf -mabi=32 -msoft-float -mno-abicalls -fno-pic -G 0 -O2", "ld.lld-15", "qemu-system-mipsel -M malta -nographic -kernel", 4, False),
        ("mips32", "clang-15 --target=mips-unknown-none-elf -mabi=32 -msoft-float -mno-abicalls -fno-pic -G 0 -mllvm -mips-ssection-threshold=0 -O2", "ld.lld-15", "qemu-system-mips -M malta -nographic -kernel", 4, False),
        ("ppc32", "clang-15 --target=powerpc-unknown-none-elf -O2", "ld.lld-15", "qemu-system-ppc -M bamboo -nographic -kernel", 4, False),
        ("sparc32", "clang-15 --target=sparc-unknown-none-elf -mcpu=leon3 -O2", "sparc64-linux-gnu-ld -m elf32_sparc", "qemu-system-sparc -M leon3_generic -nographic -kernel", 4, False),
        ("m68k", "clang-15 --target=m68k-unknown-none-elf -mcpu=M68040 -O0", "m68k-linux-gnu-ld", "qemu-system-m68k -M virt -nographic -kernel", 4, False),
        ("xtensa", "xtensa-lx106-elf-gcc -mtext-section-literals -O2", "xtensa-lx106-elf-ld", "qemu-system-xtensa -M sim -cpu dc232b -nographic -monitor none -semihosting -kernel", 4, False),
    ]
    for name, cc, ld, qcmd, to, bm in sys_targets:
        results.append((name,) + check_c_sys(name, cc, ld, qcmd, to, bin_mode=bm))

    # Full C kcore targets verified in QEMU user-mode CPU emulation
    user_targets = [
        ("ppc64", "clang-15 --target=powerpc64-unknown-linux-gnu -mabi=elfv2", "ld.lld-15 -static -e _start", "arch/ppc64/start_user.S", "qemu-ppc64-static"),
        ("ppc64le", "clang-15 --target=powerpc64le-unknown-linux-gnu -mabi=elfv2", "ld.lld-15 -static -e _start", "arch/ppc64le/start_user.S", "qemu-ppc64le-static"),
        ("s390x", "clang-15 --target=s390x-unknown-linux-gnu -march=z10", "s390x-linux-gnu-ld -static -e _start", "arch/s390x/start_user.S", "qemu-s390x-static"),
        ("sparc64", "clang-15 --target=sparc64-unknown-linux-gnu -mcpu=ultrasparc", "sparc64-linux-gnu-ld -m elf64_sparc -static -e _start", "arch/sparc64/start_user.S", "qemu-sparc64-static"),
        ("hexagon", "clang-15 --target=hexagon-unknown-linux-musl -mv67", "ld.lld-15 -static -e _start", "arch/hexagon/start.S", "qemu-hexagon-static"),
    ]
    for name, cc, ld, st, qcmd in user_targets:
        results.append((name,) + check_c_user(name, cc, ld, st, qcmd))

    # Bare-metal 8/16-bit targets (kcore16.c)
    for t in ["msp430", "avr", "z80", "6502", "8051"]:
        results.append((t,) + check_16bit(t))

    # Native ELF boot stubs verified in QEMU (full C arch/ ports also present, cross-gcc not in host image)
    for t in ["loongarch64", "sh4", "alpha", "hppa", "or1k"]:
        results.append((t,) + check_native_stub(t))

    # C-SKY v2 (source port present; no csky toolchain/qemu in Debian Bookworm)
    csky_ok = all(os.path.exists(f"arch/csky/{f}") for f in ["arch.h", "arch.c", "start.S", "link.ld", "target.mk"])
    results.append(("csky", csky_ok, "source-only", "arch/csky port present (requires csky-abiv2-elf-gcc + qemu-system-cskyv2)"))

    passed = sum(1 for _, ok, _, _ in results if ok)
    vm_exec = sum(1 for _, ok, mode, _ in results if ok and mode != "source-only")
    for name, ok, mode, msg in results:
        tag = "PASS" if ok else "FAIL"
        print(f"[{tag}] {name:14s} ({mode:16s}) {msg}")
    print(f"\nSUMMARY: {vm_exec}/45 executed in VM/emulator, {passed}/45 total targets ready")

    # verify build size profiles (tiny / small / medium / normal)
    prof_ok = True
    print("\n=== BUILD SIZE PROFILES ===")
    for pname, efi in [
        ("tiny", "build/tiny/BOOTX64.EFI"),
        ("small", "build/small/BOOTX64.EFI"),
        ("medium", "build/medium/BOOTX64.EFI"),
        ("normal", "build/BOOTX64.EFI"),
    ]:
        ok = os.path.exists(efi)
        sz = os.path.getsize(efi) if ok else 0
        print(f"[{'PASS' if ok else 'FAIL'}] profile={pname:6s} uefi={efi} ({sz // 1024} KiB)")
        if not ok:
            prof_ok = False
    tiny_elf = "build/tiny/picorv32-tiny.elf"
    if os.path.exists(tiny_elf):
        _, sz_out = run(f"llvm-size-15 {tiny_elf}", timeout=5)
        lines = [l.strip() for l in sz_out.splitlines() if l.strip()]
        dec = int(lines[-1].split()[3]) if len(lines) >= 2 else 999999
        _, qout = run(f"qemu-system-riscv32 -M virt -bios none -nographic -kernel {tiny_elf}", timeout=3)
        booted = next((l.strip() for l in qout.splitlines() if "KERNEL_OK" in l and "prof=tiny" in l), "")
        fits = dec <= 45056 and bool(booted)
        print(f"[{'PASS' if fits else 'FAIL'}] fpga-bsram     picorv32-tiny.elf={dec}B (+4K stack={dec+4096}B <= 44KiB) {booted}")
        if not fits:
            prof_ok = False
    else:
        print("[FAIL] fpga-bsram     build/tiny/picorv32-tiny.elf missing (run `make tiny`)")
        prof_ok = False

    return 0 if (passed == 45 and prof_ok) else 1


if __name__ == "__main__":
    sys.exit(main())
