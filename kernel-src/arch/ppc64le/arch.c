// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

void kcore_arch_early_init(void) {}

#ifdef KCORE_LINUX_USER
static inline long ppc_sc3(long nr, long a, long b, long c)
{
    register long r0 __asm__("r0") = nr;
    register long r3 __asm__("r3") = a;
    register long r4 __asm__("r4") = b;
    register long r5 __asm__("r5") = c;
    __asm__ volatile("sc" : "+r"(r0), "+r"(r3) : "r"(r4), "r"(r5) : "memory", "cr0", "r6", "r7", "r8", "r9", "r10", "r11", "r12");
    return r3;
}
void kcore_arch_putc(char c) { ppc_sc3(4, 1, (long)&c, 1); }
void kcore_arch_halt(void) { ppc_sc3(234, 0, 0, 0); for (;;) ; }
#else
void kcore_arch_putc(char c)
{
    /* spapr H_PUT_TERM_CHAR (0x58): r4=vtermno(0), r5=len(1), r6=char in MSB */
    register uint64_t r3 __asm__("r3") = 0x58;
    register uint64_t r4 __asm__("r4") = 0;
    register uint64_t r5 __asm__("r5") = 1;
    register uint64_t r6 __asm__("r6") = ((uint64_t)(uint8_t)c) << 56;
    __asm__ volatile("sc 1" : "+r"(r3), "+r"(r4), "+r"(r5), "+r"(r6) :: "memory", "cc");
}
void kcore_arch_halt(void)
{
    for (;;)
        __asm__ volatile("or 27, 27, 27");
}
#endif

uint64_t kcore_arch_cycles(void)
{
    uint64_t tb;
    __asm__ volatile("mfspr %0, 268" : "=r"(tb));
    return tb;
}
uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("sync" ::: "memory"); }
uint16_t kcore_arch_id(void) { return RIEF_ARCH_PPC64LE; }
const char *kcore_arch_drivers(void) { return "spapr-vty,timebase,radix-mmu"; }
