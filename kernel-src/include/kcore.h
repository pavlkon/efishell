// SPDX-License-Identifier: GPL-2.0-only
#ifndef KCORE_H
#define KCORE_H

#include <stdint.h>
#include <stddef.h>
#include "arch_targets.h"

/* portable freestanding kernel core; zero dependency on os/ or libc */

void kcore_arch_early_init(void);
void kcore_arch_putc(char c);
uint64_t kcore_arch_cycles(void);
uint32_t kcore_arch_irq_save(void);
void kcore_arch_irq_restore(uint32_t flags);
void kcore_arch_barrier(void);
void kcore_arch_halt(void);
uint16_t kcore_arch_id(void);
const char *kcore_arch_drivers(void);

void kcore_puts(const char *s);
void kcore_putu(uint64_t v);
void kcore_puthex(uint64_t v);
void kcore_main(void);

#endif
