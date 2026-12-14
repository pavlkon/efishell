// SPDX-License-Identifier: GPL-2.0-only
#include <stdint.h>
#include <unistd.h>
#include <stdlib.h>

extern void kcore16_main(void);

void k16_arch_init(void) {}

void k16_arch_putc(char c)
{
    write(1, &c, 1);
}

void k16_arch_halt(void)
{
    exit(0);
}

uint8_t k16_arch_id(void) { return 40; }
const char *k16_arch_name(void) { return "6502"; }
const char *k16_arch_drivers(void) { return "acia-6551,via-6522,sim65-pv"; }
uint8_t k16_arch_is_be(void) { return 0; }

int main(void)
{
    kcore16_main();
    return 0;
}
