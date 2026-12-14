// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

/* qemu m68k virt goldfish tty at 0xff008000 */
#define GF_TTY_PUT (*(volatile uint32_t *)0xff008000U)
#define GF_RTC_LO (*(volatile uint32_t *)0xff006000U)

void kcore_arch_early_init(void) {}

void kcore_arch_putc(char c) { GF_TTY_PUT = (uint32_t)(uint8_t)c; }

uint64_t kcore_arch_cycles(void) { return GF_RTC_LO; }
uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("nop" ::: "memory"); }
void kcore_arch_halt(void)
{
    for (;;)
        ;
}
uint16_t kcore_arch_id(void) { return RIEF_ARCH_M68K; }
const char *kcore_arch_drivers(void) { return "goldfish-tty,goldfish-rtc,virtio-mmio"; }
