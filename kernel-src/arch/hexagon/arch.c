// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

void kcore_arch_early_init(void) {}

static inline long hex_sc3(long nr, long a, long b, long c)
{
    register long r6 __asm__("r6") = nr;
    register long r0 __asm__("r0") = a;
    register long r1 __asm__("r1") = b;
    register long r2 __asm__("r2") = c;
    __asm__ volatile("trap0(#1)" : "+r"(r0) : "r"(r6), "r"(r1), "r"(r2) : "memory");
    return r0;
}

void kcore_arch_putc(char c) { hex_sc3(64, 1, (long)&c, 1); }

uint64_t kcore_arch_cycles(void)
{
    static uint64_t c;
    return ++c * 32ULL;
}

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("barrier" ::: "memory"); }
void kcore_arch_halt(void) { hex_sc3(94, 0, 0, 0); for (;;) ; }
uint16_t kcore_arch_id(void) { return RIEF_ARCH_HEXAGON; }
const char *kcore_arch_drivers(void) { return "q6-angel,qtimer,l2vic"; }
