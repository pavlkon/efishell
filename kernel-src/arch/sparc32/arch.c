// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* leon3 apbuart at 0x80000100 */
#define APBUART_DATA (*(volatile uint32_t *)0x80000100U)
#define APBUART_STAT (*(volatile uint32_t *)0x80000104U)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c)
{
    while (!(APBUART_STAT & 0x04u))
        ;
    APBUART_DATA = (uint32_t)(uint8_t)c;
}

uint64_t kcore_arch_cycles(void)
{
    static uint64_t c;
    return ++c * 64ULL;
}

uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("stbar" ::: "memory"); }
void kcore_arch_halt(void)
{
    /* ta 0 triggers error mode / halt on leon3 */
    __asm__ volatile("ta 0");
    for (;;)
        ;
}
uint16_t kcore_arch_id(void) { return RIEF_ARCH_SPARC32; }
const char *kcore_arch_drivers(void) { return "leon3-apbuart,gptimer,irqmp"; }
