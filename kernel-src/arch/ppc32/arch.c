// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* ppc440ep bamboo uart0 at 0xef600300 */
#define UART_THR (*(volatile uint8_t *)0xef600300U)
#define UART_LSR (*(volatile uint8_t *)0xef600305U)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(UART_LSR & 0x20))
        ;
    UART_THR = (uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    uint32_t lo;
    __asm__ volatile("mftb %0" : "=r"(lo));
    return lo;
}

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("sync" ::: "memory"); }
void kcore_arch_halt(void) { for (;;) ; }
uint16_t kcore_arch_id(void) { return RIEF_ARCH_PPC32; }
const char *kcore_arch_drivers(void) { return "ppc440-ns16550a,booke-tb,uic"; }
