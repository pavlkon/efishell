// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

static inline uint8_t inb(uint16_t p)
{
    uint8_t v;
    __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(p));
    return v;
}

static inline void outb(uint16_t p, uint8_t v)
{
    __asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(p));
}

void kcore_arch_early_init(void)
{
    outb(0x3f9, 0x00);
    outb(0x3fb, 0x80);
    outb(0x3f8, 0x01);
    outb(0x3f9, 0x00);
    outb(0x3fb, 0x03);
    outb(0x3fa, 0xc7);
}

void kcore_arch_putc(char c)
{
    while (!(inb(0x3fd) & 0x20))
        ;
    outb(0x3f8, (uint8_t)c);
}

uint64_t kcore_arch_cycles(void)
{
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

uint32_t kcore_arch_irq_save(void)
{
    uint32_t fl;
    __asm__ volatile("pushfl; popl %0; cli" : "=r"(fl) :: "memory");
    return fl;
}

void kcore_arch_irq_restore(uint32_t fl)
{
    __asm__ volatile("pushl %0; popfl" : : "r"(fl) : "memory", "cc");
}

void kcore_arch_barrier(void) { __asm__ volatile("lock addl $0, (%%esp)" ::: "memory"); }

void kcore_arch_halt(void)
{
    /* qemu isa-debug-exit at 0xf4 */
    outb(0xf4, 0x00);
    for (;;)
        __asm__ volatile("cli; hlt");
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_X86_32; }
const char *kcore_arch_drivers(void) { return "ns16550a,pit,rdtsc,cmos-rtc"; }
