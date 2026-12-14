// SPDX-License-Identifier: GPL-2.0-only
#include <stdint.h>

extern void kcore16_main(void);

/* fixed ram console buffer at 0xc000 + sio port 0x01 for ucsim sz80 */
__sfr __at(0x01) SIO_DATA;
static volatile uint8_t *const zlog = (volatile uint8_t *)0xc000;
static uint16_t zpos;

void k16_arch_init(void)
{
    zpos = 0;
    zlog[0] = 0;
}

void k16_arch_putc(char c)
{
    SIO_DATA = (uint8_t)c;
    if (zpos < 254) {
        zlog[zpos++] = (uint8_t)c;
        zlog[zpos] = 0;
    }
}

void k16_arch_halt(void)
{
    __asm__("di");
    __asm__("halt");
    for (;;)
        ;
}

uint8_t k16_arch_id(void) { return 39; }
const char *k16_arch_name(void) { return "z80"; }
const char *k16_arch_drivers(void) { return "z80-sio,z80-ctc,pio"; }
uint8_t k16_arch_is_be(void) { return 0; }

void main(void)
{
    kcore16_main();
}
