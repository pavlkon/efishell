// SPDX-License-Identifier: GPL-2.0-only
#include <stdint.h>

/* usci_a0 txbuf + fixed ram console ring at 0x0200 for mspdebug sim */
#define UCA0TXBUF (*(volatile uint8_t *)0x0067)
static volatile uint8_t *const log_buf = (volatile uint8_t *)0x0200;
static uint16_t log_pos;

void k16_arch_init(void)
{
    log_pos = 0;
    log_buf[0] = 0;
}

void k16_arch_putc(char c)
{
    UCA0TXBUF = (uint8_t)c;
    if (log_pos < 254) {
        log_buf[log_pos++] = (uint8_t)c;
        log_buf[log_pos] = 0;
    }
}

void k16_arch_halt(void)
{
    __asm__ volatile("bis #0x0010, r2");
    for (;;)
        ;
}

uint8_t k16_arch_id(void) { return 37; }
const char *k16_arch_name(void) { return "msp430"; }
const char *k16_arch_drivers(void) { return "usci-a0,wdt-a,timer-a"; }
uint8_t k16_arch_is_be(void) { return 0; }

uint16_t __mspabi_divu(uint16_t a, uint16_t b)
{
    uint16_t q = 0;
    if (!b)
        return 0;
    while (a >= b) {
        a -= b;
        ++q;
    }
    return q;
}

uint16_t __mspabi_mpyi(uint16_t a, uint16_t b)
{
    uint16_t r = 0;
    while (b) {
        if (b & 1)
            r += a;
        a <<= 1;
        b >>= 1;
    }
    return r;
}
