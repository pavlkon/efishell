// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

void kcore_arch_early_init(void) {}

#ifdef KCORE_LINUX_USER
static inline long sparc_sc3(long nr, long a, long b, long c)
{
    register long g1 __asm__("g1") = nr;
    register long o0 __asm__("o0") = a;
    register long o1 __asm__("o1") = b;
    register long o2 __asm__("o2") = c;
    __asm__ volatile("ta 0x6d" : "+r"(o0) : "r"(g1), "r"(o1), "r"(o2) : "memory", "cc");
    return o0;
}
void kcore_arch_putc(char c) { sparc_sc3(4, 1, (long)&c, 1); }
void kcore_arch_halt(void) { sparc_sc3(188, 0, 0, 0); for (;;) ; }
#else
static inline void phys_stb(uint64_t addr, uint8_t v)
{
    __asm__ volatile("stba %0, [%1] 0x15" :: "r"(v), "r"(addr) : "memory");
}
static inline uint8_t phys_ldb(uint64_t addr)
{
    uint8_t v;
    __asm__ volatile("lduba [%1] 0x15, %0" : "=r"(v) : "r"(addr));
    return v;
}
void kcore_arch_putc(char c)
{
    const uint64_t base = 0x1fe020003f8ULL;
    while (!(phys_ldb(base + 5) & 0x20))
        ;
    phys_stb(base, (uint8_t)c);
}
void kcore_arch_halt(void) { for (;;) ; }
#endif

uint64_t kcore_arch_cycles(void)
{
    static uint64_t t;
    return ++t * 64ULL;
}
uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("membar #Sync" ::: "memory"); }
uint16_t kcore_arch_id(void) { return RIEF_ARCH_SPARC64; }
const char *kcore_arch_drivers(void) { return "sun4u-ns16550a,tick,openfirmware"; }
