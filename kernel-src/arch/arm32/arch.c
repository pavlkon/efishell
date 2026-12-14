// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

#define PL011_DR (*(volatile uint32_t *)0x101f1000U)
#define PL011_FR (*(volatile uint32_t *)0x101f1018U)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (PL011_FR & (1u << 5))
        ;
    PL011_DR = (uint32_t)(uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    static uint64_t ctr;
    return ++ctr * 1000ULL;
}

uint32_t kcore_arch_irq_save(void)
{
    uint32_t cpsr;
    __asm__ volatile("mrs %0, cpsr; cpsid i" : "=r"(cpsr) :: "memory");
    return cpsr;
}

void kcore_arch_irq_restore(uint32_t fl)
{
    __asm__ volatile("msr cpsr_c, %0" : : "r"(fl) : "memory");
}

void kcore_arch_barrier(void) { __asm__ volatile("dmb" ::: "memory"); }

void kcore_arch_halt(void)
{
    /* arm semihosting sys_exit_extended */
    register uint32_t r0 __asm__("r0") = 0x18;
    register uint32_t r1 __asm__("r1") = 0x20026;
    __asm__ volatile("svc #0x123456" : "+r"(r0) : "r"(r1));
    for (;;)
        __asm__ volatile("wfe");
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_ARM32; }
const char *kcore_arch_drivers(void) { return "pl011,gicv2,armv7-cp15"; }
