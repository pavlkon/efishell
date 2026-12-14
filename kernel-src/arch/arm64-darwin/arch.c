// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* qemu virt pl011 uart0 */
#define PL011_DR (*(volatile uint32_t *)0x09000000UL)
#define PL011_FR (*(volatile uint32_t *)0x09000018UL)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (PL011_FR & (1u << 5))
        ;
    PL011_DR = (uint32_t)(uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    uint64_t v;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(v));
    return v;
}

uint32_t kcore_arch_irq_save(void)
{
    uint64_t daif;
    __asm__ volatile("mrs %0, daif; msr daifset, #2" : "=r"(daif) :: "memory");
    return (uint32_t)daif;
}

void kcore_arch_irq_restore(uint32_t fl)
{
    uint64_t v = fl;
    __asm__ volatile("msr daif, %0" : : "r"(v) : "memory");
}

void kcore_arch_barrier(void) { __asm__ volatile("dmb sy" ::: "memory"); }

void kcore_arch_halt(void)
{
    /* psci system_off via hvc #0 */
    register uint64_t x0 __asm__("x0") = 0x84000008UL;
    __asm__ volatile("hvc #0" : "+r"(x0));
    for (;;)
        __asm__ volatile("wfe");
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_ARM64_DARWIN; }
const char *kcore_arch_drivers(void) { return "pl011,aic-compat,16k-page,cntvct"; }
