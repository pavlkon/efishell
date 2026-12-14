// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* or1k-sim ns16550a uart at 0x90000000 */
#define OR1K_UART_THR (*(volatile uint8_t *)0x90000000U)
#define OR1K_UART_LSR (*(volatile uint8_t *)0x90000005U)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(OR1K_UART_LSR & 0x20))
        ;
    OR1K_UART_THR = (uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    static uint64_t c;
    return ++c * 16ULL;
}

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("l.msync" ::: "memory"); }
void kcore_arch_halt(void)
{
    __asm__ volatile("l.nop 1");
    for (;;)
        ;
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_OR1K; }
const char *kcore_arch_drivers(void) { return "or1k-ns16550a,ttcr,ompic"; }
