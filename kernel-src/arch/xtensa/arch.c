// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

void kcore_arch_early_init(void) {}

/* xtensa iss simcall ABI: a2=syscall(4=write,1=exit), a3..a5=args */
void kcore_arch_putc(char c)
{
    register uint32_t a2 __asm__("a2") = 4;
    register uint32_t a3 __asm__("a3") = 1;
    register uint32_t a4 __asm__("a4") = (uint32_t)(uintptr_t)&c;
    register uint32_t a5 __asm__("a5") = 1;
    __asm__ volatile("simcall" : "+r"(a2), "+r"(a3) : "r"(a4), "r"(a5) : "memory");
}

uint64_t kcore_arch_cycles(void)
{
    uint32_t cc;
    __asm__ volatile("rsr %0, ccount" : "=r"(cc));
    return cc;
}

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("memw" ::: "memory"); }

void kcore_arch_halt(void)
{
    register uint32_t a2 __asm__("a2") = 1;
    register uint32_t a3 __asm__("a3") = 0;
    __asm__ volatile("simcall" : "+r"(a2) : "r"(a3) : "memory");
    for (;;)
        ;
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_XTENSA; }
const char *kcore_arch_drivers(void) { return "xtensa-simcall,ccount,lx-uart"; }
