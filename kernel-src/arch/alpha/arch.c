// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* typhoon/clipper isa io space com1 */
#define ALPHA_COM1_THR (*(volatile uint8_t *)0xfffffc01fc0003f8ULL)
#define ALPHA_COM1_LSR (*(volatile uint8_t *)0xfffffc01fc0003fdULL)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(ALPHA_COM1_LSR & 0x20))
        ;
    ALPHA_COM1_THR = (uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    uint64_t c;
    __asm__ volatile("rpcc %0" : "=r"(c));
    return c;
}

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("mb" ::: "memory"); }
void kcore_arch_halt(void)
{
    for (;;)
        __asm__ volatile("call_pal 0");
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_ALPHA; }
const char *kcore_arch_drivers(void) { return "clipper-ns16550a,rpcc,palcode"; }
