// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* sh7751 scif uart at 0xffe80000 */
#define SCIF_SCFSR (*(volatile uint16_t *)0xffe80010U)
#define SCIF_SCFTDR (*(volatile uint8_t *)0xffe8000cU)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(SCIF_SCFSR & 0x0020U))
        ;
    SCIF_SCFTDR = (uint8_t)c;
    SCIF_SCFSR &= (uint16_t)~0x0020U;
}

uint64_t kcore_arch_cycles(void)
{
    static uint64_t c;
    return ++c * 16ULL;
}

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("nop" ::: "memory"); }
void kcore_arch_halt(void)
{
    for (;;)
        __asm__ volatile("sleep");
}

uint16_t kcore_arch_id(void) { return RIEF_ARCH_SH4; }
const char *kcore_arch_drivers(void) { return "sh-scif,tmu,r2d-intc"; }
