// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* c-sky nationalchip/qemu dw-apb-uart0 at 0x10015000 */
#define CSKY_UART_THR (*(volatile uint32_t *)0x10015000U)
#define CSKY_UART_LSR (*(volatile uint32_t *)0x10015014U)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(CSKY_UART_LSR & 0x20U))
        ;
    CSKY_UART_THR = (uint32_t)(uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    static uint64_t c;
    return ++c * 32ULL;
}

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("sync" ::: "memory"); }
void kcore_arch_halt(void)
{
    for (;;)
        __asm__ volatile("wait");
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_CSKY; }
const char *kcore_arch_drivers(void) { return "dw-apb-uart,csky-mptimer,intc"; }
