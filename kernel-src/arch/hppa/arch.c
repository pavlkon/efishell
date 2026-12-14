// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* pa-risc dino/lasi ns16550a serial0 at 0xf0800800 */
#define HPPA_UART_THR (*(volatile uint8_t *)0xf0800800U)
#define HPPA_UART_LSR (*(volatile uint8_t *)0xf0800805U)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(HPPA_UART_LSR & 0x20))
        ;
    HPPA_UART_THR = (uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    uint32_t c;
    __asm__ volatile("mfctl %%cr16, %0" : "=r"(c));
    return c;
}

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("sync" ::: "memory"); }
void kcore_arch_halt(void) { for (;;) ; }

uint16_t kcore_arch_id(void) { return RIEF_ARCH_HPPA; }
const char *kcore_arch_drivers(void) { return "dino-ns16550a,cr16-itimer,pdc"; }
