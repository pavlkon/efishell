// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* loongarch64 virt ns16550a uart0 at 0x1fe001e0 */
#define LA_UART_THR (*(volatile uint8_t *)0x1fe001e0ULL)
#define LA_UART_LSR (*(volatile uint8_t *)0x1fe001e5ULL)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(LA_UART_LSR & 0x20))
        ;
    LA_UART_THR = (uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    uint64_t v = 0, id = 0;
    __asm__ volatile("rdtime.d %0, %1" : "=r"(v), "=r"(id));
    return v;
}

uint32_t kcore_arch_irq_save(void)
{
    uint32_t crmd;
    __asm__ volatile("csrrd %0, 0x0" : "=r"(crmd));
    return crmd;
}

void kcore_arch_irq_restore(uint32_t fl)
{
    __asm__ volatile("csrwr %0, 0x0" :: "r"(fl) : "memory");
}

void kcore_arch_barrier(void) { __asm__ volatile("dbar 0" ::: "memory"); }
void kcore_arch_halt(void)
{
    for (;;)
        __asm__ volatile("idle 0");
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_LOONGARCH64; }
const char *kcore_arch_drivers(void) { return "ns16550a,rdtime,virtio-mmio,fdt"; }
