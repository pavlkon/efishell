// SPDX-License-Identifier: GPL-2.0-only
#ifndef ARCH_TARGETS_H
#define ARCH_TARGETS_H

#include <stdint.h>

#define RIEF_ARCH_X64 1u
#define RIEF_ARCH_X86_64 RIEF_ARCH_X64
#define RIEF_ARCH_X64_WINDOWS 2u
#define RIEF_ARCH_ARM64 3u
#define RIEF_ARCH_ARM64_WINDOWS 4u
#define RIEF_ARCH_ARM64_DARWIN 5u
#define RIEF_ARCH_RV64GC 6u
#define RIEF_ARCH_RV64IMAC 7u
#define RIEF_ARCH_RV64IM 8u
#define RIEF_ARCH_RV64I 9u
#define RIEF_ARCH_LOONGARCH64 10u
#define RIEF_ARCH_PPC64LE 11u
#define RIEF_ARCH_PPC64 12u
#define RIEF_ARCH_MIPS64EL 13u
#define RIEF_ARCH_MIPS64 14u
#define RIEF_ARCH_S390X 15u
#define RIEF_ARCH_SPARC64 16u
#define RIEF_ARCH_X86_32 17u
#define RIEF_ARCH_ARM32 18u
#define RIEF_ARCH_THUMB2 19u
#define RIEF_ARCH_RV32GC 20u
#define RIEF_ARCH_RV32IMAC 21u
#define RIEF_ARCH_RV32IMC 22u
#define RIEF_ARCH_RV32IM 23u
#define RIEF_ARCH_RV32IC 24u
#define RIEF_ARCH_RV32I 25u
#define RIEF_ARCH_RV32E 26u
#define RIEF_ARCH_PICORV32 27u
#define RIEF_ARCH_PICORV32IM 28u
#define RIEF_ARCH_PPC32 29u
#define RIEF_ARCH_MIPS32EL 30u
#define RIEF_ARCH_MIPS32 31u
#define RIEF_ARCH_SPARC32 32u
#define RIEF_ARCH_M68K 33u
#define RIEF_ARCH_HEXAGON 34u
#define RIEF_ARCH_XTENSA 35u
#define RIEF_ARCH_CSKY 36u
#define RIEF_ARCH_MSP430 37u
#define RIEF_ARCH_AVR 38u
#define RIEF_ARCH_Z80 39u
#define RIEF_ARCH_6502 40u
#define RIEF_ARCH_8051 41u
#define RIEF_ARCH_SH4 42u
#define RIEF_ARCH_ALPHA 43u
#define RIEF_ARCH_HPPA 44u
#define RIEF_ARCH_OR1K 45u
#define RIEF_ARCH_COUNT 45u

/* extended rief relocations beyond x64 v1.0 */
#define RIEF_RELOC_ABS32 5u
#define RIEF_RELOC_ABS16 6u
#define RIEF_RELOC_PCREL26 7u
#define RIEF_RELOC_HI20_LO12 8u
#define RIEF_RELOC_CALL26 9u
#define RIEF_RELOC_GOT_PCREL 10u

#define K_ARCH_F_BIG_ENDIAN (1u << 0)
#define K_ARCH_F_HWFP (1u << 1)
#define K_ARCH_F_SOFTFP (1u << 2)
#define K_ARCH_F_THREADS (1u << 3)
#define K_ARCH_F_MMU (1u << 4)
#define K_ARCH_F_BARE (1u << 5)
#define K_ARCH_F_COMPRESSED (1u << 6)
#define K_ARCH_F_EMBEDDED_REG (1u << 7)
#define K_ARCH_F_PICORV_IRQ (1u << 8)
#define K_ARCH_F_WIN_ABI (1u << 9)
#define K_ARCH_F_DARWIN_ABI (1u << 10)
#define K_ARCH_F_HARVARD (1u << 11)
#define K_ARCH_F_VLIW (1u << 12)
#define K_ARCH_F_REG_WINDOWS (1u << 13)
#define K_ARCH_F_BRANCH_DELAY (1u << 14)

typedef struct {
    uint16_t id;
    uint8_t bits;
    uint8_t ptr_bytes;
    uint32_t flags;
    uint32_t page_size;
    const char *name;
    const char *isa;
    const char *quirks;
} k_arch_desc;

static const k_arch_desc k_arch_table[] = {
    {RIEF_ARCH_X64, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU, 4096, "x64", "x86-64", "4-level pml4, sysv/uefi, apic+tsc"},
    {RIEF_ARCH_X64_WINDOWS, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_WIN_ABI, 4096, "x64-windows", "x86-64", "ms-abi 32b shadow space, pe/coff"},
    {RIEF_ARCH_ARM64, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU, 4096, "arm64", "aarch64", "el1/el2, gicv2/v3, pl011, cntvct"},
    {RIEF_ARCH_ARM64_WINDOWS, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_WIN_ABI, 4096, "arm64-windows", "aarch64", "pe/coff, x18 teb reserved"},
    {RIEF_ARCH_ARM64_DARWIN, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_DARWIN_ABI, 16384, "arm64-darwin", "aarch64", "16k pages, x18 reserved, pac/bti"},
    {RIEF_ARCH_RV64GC, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_COMPRESSED, 4096, "rv64gc", "riscv64", "sv39/sv48, clint+plic, imafd+c"},
    {RIEF_ARCH_RV64IMAC, 64, 8, K_ARCH_F_SOFTFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_COMPRESSED, 4096, "rv64imac", "riscv64", "no fpu, a-ext lr/sc+amo, rvc"},
    {RIEF_ARCH_RV64IM, 64, 8, K_ARCH_F_SOFTFP | K_ARCH_F_MMU, 4096, "rv64im", "riscv64", "no atomics (irq-masked locks), no rvc"},
    {RIEF_ARCH_RV64I, 64, 8, K_ARCH_F_SOFTFP | K_ARCH_F_MMU, 4096, "rv64i", "riscv64", "soft mul/div, no atomics, base isa"},
    {RIEF_ARCH_LOONGARCH64, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU, 16384, "loongarch64", "loongarch64", "csr crmd/prmd, 16k default page, rdtime.d"},
    {RIEF_ARCH_PPC64LE, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU, 65536, "ppc64le", "ppc64le", "elfv2 abi, 64k page, r2 toc, mftb"},
    {RIEF_ARCH_PPC64, 64, 8, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU, 65536, "ppc64", "ppc64", "big-endian elfv1/v2, hpt/radix, mftb"},
    {RIEF_ARCH_MIPS64EL, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_BRANCH_DELAY, 4096, "mips64el", "mips64el", "branch delay slots, cp0 count/compare"},
    {RIEF_ARCH_MIPS64, 64, 8, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_BRANCH_DELAY, 4096, "mips64", "mips64", "big-endian, branch delay slots, kseg0/1"},
    {RIEF_ARCH_S390X, 64, 8, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU, 4096, "s390x", "s390x", "big-endian, sclp console, stckf clock, 160b frame"},
    {RIEF_ARCH_SPARC64, 64, 8, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_REG_WINDOWS | K_ARCH_F_BRANCH_DELAY, 8192, "sparc64", "sparcv9", "2047b stack bias, reg windows, delay slots"},
    {RIEF_ARCH_X86_32, 32, 4, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU, 4096, "x86-32", "i386", "32b paged/pae, multiboot, pic/apic"},
    {RIEF_ARCH_ARM32, 32, 4, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU, 4096, "arm32", "armv7", "svc/irq banked regs, cp15 mmu, pl011"},
    {RIEF_ARCH_THUMB2, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_THREADS | K_ARCH_F_COMPRESSED, 4096, "thumb2", "thumbv7", "thumb-2 only, nvic/systick or virt"},
    {RIEF_ARCH_RV32GC, 32, 4, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_COMPRESSED, 4096, "rv32gc", "riscv32", "sv32, clint+plic, imafd+c"},
    {RIEF_ARCH_RV32IMAC, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_THREADS | K_ARCH_F_MMU | K_ARCH_F_COMPRESSED, 4096, "rv32imac", "riscv32", "sv32, softfp, amo+rvc"},
    {RIEF_ARCH_RV32IMC, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_COMPRESSED, 4096, "rv32imc", "riscv32", "no atomics, compressed insns, m-mode"},
    {RIEF_ARCH_RV32IM, 32, 4, K_ARCH_F_SOFTFP, 4096, "rv32im", "riscv32", "32b insns only, hw mul/div, no atomics"},
    {RIEF_ARCH_RV32IC, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_COMPRESSED, 4096, "rv32ic", "riscv32", "soft mul/div, compressed insns"},
    {RIEF_ARCH_RV32I, 32, 4, K_ARCH_F_SOFTFP, 4096, "rv32i", "riscv32", "base 32b risc-v, soft mul/div"},
    {RIEF_ARCH_RV32E, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_EMBEDDED_REG, 4096, "rv32e", "riscv32e", "16 gprs (x0-x15) embedded abi"},
    {RIEF_ARCH_PICORV32, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_PICORV_IRQ | K_ARCH_F_BARE, 4096, "picorv32", "riscv32", "picorv32 custom irq regs q0-q3, no csr"},
    {RIEF_ARCH_PICORV32IM, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_PICORV_IRQ | K_ARCH_F_BARE, 4096, "picorv32im", "riscv32", "picorv32 + hw mul/div, custom irq"},
    {RIEF_ARCH_PPC32, 32, 4, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_HWFP | K_ARCH_F_MMU, 4096, "ppc32", "ppc32", "big-endian, booke/classic, mftb"},
    {RIEF_ARCH_MIPS32EL, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_MMU | K_ARCH_F_BRANCH_DELAY, 4096, "mips32el", "mips32el", "o32 abi, branch delay slots, malta uart"},
    {RIEF_ARCH_MIPS32, 32, 4, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_SOFTFP | K_ARCH_F_MMU | K_ARCH_F_BRANCH_DELAY, 4096, "mips32", "mips32", "big-endian o32, delay slots, malta uart"},
    {RIEF_ARCH_SPARC32, 32, 4, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_SOFTFP | K_ARCH_F_MMU | K_ARCH_F_REG_WINDOWS | K_ARCH_F_BRANCH_DELAY, 4096, "sparc32", "sparc32", "leon3 apbuart, reg windows, delay slots"},
    {RIEF_ARCH_M68K, 32, 4, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_SOFTFP | K_ARCH_F_MMU, 4096, "m68k", "m68k", "big-endian, split d0-d7/a0-a7, goldfish tty"},
    {RIEF_ARCH_HEXAGON, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_VLIW, 4096, "hexagon", "hexagon", "vliw 4-slot packets, hardware loops, qdsp6"},
    {RIEF_ARCH_XTENSA, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_REG_WINDOWS, 4096, "xtensa", "xtensa", "call0/windowed abi, literal pools, iss/lx60"},
    {RIEF_ARCH_CSKY, 32, 4, K_ARCH_F_SOFTFP | K_ARCH_F_MMU, 4096, "csky", "cskyv2", "16/32b mixed insns, cr0-cr31, vic"},
    {RIEF_ARCH_MSP430, 16, 2, K_ARCH_F_SOFTFP | K_ARCH_F_BARE, 512, "msp430", "msp430", "16b von-neumann, 64k addr space, low-power lpm"},
    {RIEF_ARCH_AVR, 16, 2, K_ARCH_F_SOFTFP | K_ARCH_F_BARE | K_ARCH_F_HARVARD, 256, "avr", "avr", "8b alu 16b ptr, harvard flash/sram, atmega2560"},
    {RIEF_ARCH_Z80, 16, 2, K_ARCH_F_SOFTFP | K_ARCH_F_BARE, 256, "z80", "z80", "8b alu 16b addr, port i/o, ix/iy index regs"},
    {RIEF_ARCH_6502, 16, 2, K_ARCH_F_SOFTFP | K_ARCH_F_BARE, 256, "6502", "6502", "256b zero-page, 256b hw stack at 0x0100"},
    {RIEF_ARCH_8051, 16, 2, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_SOFTFP | K_ARCH_F_BARE | K_ARCH_F_HARVARD, 256, "8051", "8051", "harvard iram/xdata/code, big-endian 16b"},
    {RIEF_ARCH_SH4, 32, 4, K_ARCH_F_HWFP | K_ARCH_F_MMU | K_ARCH_F_BRANCH_DELAY, 4096, "sh4", "sh4", "16b fixed insns, delay slots, scif uart"},
    {RIEF_ARCH_ALPHA, 64, 8, K_ARCH_F_HWFP | K_ARCH_F_THREADS | K_ARCH_F_MMU, 8192, "alpha", "alpha", "8k pages, palcode, weak memory ordering"},
    {RIEF_ARCH_HPPA, 32, 4, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_HWFP | K_ARCH_F_MMU | K_ARCH_F_BRANCH_DELAY, 4096, "hppa", "hppa", "big-endian, upward-growing stack, nullification"},
    {RIEF_ARCH_OR1K, 32, 4, K_ARCH_F_BIG_ENDIAN | K_ARCH_F_SOFTFP | K_ARCH_F_MMU | K_ARCH_F_BRANCH_DELAY, 8192, "or1k", "or1k", "big-endian, 8k pages, sprs, delay slots"}
};

static inline const k_arch_desc *k_arch_find_by_id(uint16_t id)
{
    for (unsigned i = 0; i < sizeof(k_arch_table) / sizeof(k_arch_table[0]); ++i) {
        if (k_arch_table[i].id == id)
            return &k_arch_table[i];
    }
    return 0;
}

#endif
