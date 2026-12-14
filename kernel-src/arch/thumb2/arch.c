// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* lm3s6965 stellaris uart0 */
#define UART0_DR (*(volatile uint32_t *)0x4000c000U)
#define UART0_FR (*(volatile uint32_t *)0x4000c018U)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (UART0_FR & (1u << 5))
        ;
    UART0_DR = (uint32_t)(uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    return *(volatile uint32_t *)0xe000e018U;
}

uint32_t kcore_arch_irq_save(void)
{
    uint32_t pm;
    __asm__ volatile("mrs %0, primask; cpsid i" : "=r"(pm) :: "memory");
    return pm;
}

void kcore_arch_irq_restore(uint32_t fl)
{
    __asm__ volatile("msr primask, %0" : : "r"(fl) : "memory");
}

void kcore_arch_barrier(void) { __asm__ volatile("dmb" ::: "memory"); }

void kcore_arch_halt(void)
{
    /* thumb semihosting bkpt 0xab sys_exit */
    register uint32_t r0 __asm__("r0") = 0x18;
    register uint32_t r1 __asm__("r1") = 0x20026;
    __asm__ volatile("bkpt #0xab" : "+r"(r0) : "r"(r1));
    for (;;)
        __asm__ volatile("wfi");
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_THUMB2; }
const char *kcore_arch_drivers(void) { return "stellaris-uart0,systick,nvic"; }
