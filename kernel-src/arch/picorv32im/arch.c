// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* qemu virt ns16550a uart and sifive test finisher */
#define UART_THR (*(volatile uint8_t *)0x10000000UL)
#define UART_LSR (*(volatile uint8_t *)0x10000005UL)
#define CLINT_MTIME_LO (*(volatile uint32_t *)0x0200bff8UL)
#define SIFIVE_TEST (*(volatile uint32_t *)0x00100000UL)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(UART_LSR & 0x20))
        ;
    UART_THR = (uint8_t)c;
}

uint64_t kcore_arch_cycles(void) { return CLINT_MTIME_LO; }

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }

void kcore_arch_barrier(void) { __asm__ volatile("fence iorw, iorw" ::: "memory"); }

void kcore_arch_halt(void)
{
    SIFIVE_TEST = 0x5555u;
    for (;;)
        ;
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_PICORV32IM; }
const char *kcore_arch_drivers(void) { return "ns16550a,picorv-irq,hw-mul"; }
