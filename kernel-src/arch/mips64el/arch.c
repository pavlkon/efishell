// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* malta isa com1 uart in uncached kseg1 */
#define UART_THR (*(volatile uint8_t *)(0xffffffffb80003f8ULL + 0))
#define UART_LSR (*(volatile uint8_t *)(0xffffffffb80003f8ULL + 5))
#define MALTA_RST (*(volatile uint32_t *)(0xffffffffbf000500ULL))

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(UART_LSR & 0x20))
        ;
    UART_THR = (uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    uint32_t c;
    __asm__ volatile("mfc0 %0, $9" : "=r"(c));
    return c;
}

uint32_t kcore_arch_irq_save(void)
{
    uint32_t s;
    __asm__ volatile("mfc0 %0, $12" : "=r"(s));
    return s;
}

void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("sync" ::: "memory"); }

void kcore_arch_halt(void)
{
    MALTA_RST = 0x42u;
    for (;;)
        ;
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_MIPS64EL; }
const char *kcore_arch_drivers(void) { return "malta-ns16550a,cp0-count,gt64120"; }
