// SPDX-License-Identifier: GPL-2.0-only
typedef unsigned char u8;
typedef unsigned short u16;
extern void kcore16_main(void);

__sfr __at(0x98) SCON;
__sfr __at(0x99) SBUF;
__sfr __at(0x89) TMOD;
__sfr __at(0x8d) TH1;
__sbit __at(0x99) TI;
__sbit __at(0x8e) TR1;
__sfr __at(0x87) PCON;

static __xdata volatile u8 *const log8051 = (__xdata volatile u8 *)0x0200;
static u16 pos8051;

void k16_arch_init(void)
{
    TMOD = 0x20;
    TH1 = 0xfd;
    SCON = 0x50;
    TR1 = 1;
    TI = 1;
    pos8051 = 0;
    log8051[0] = 0;
}

void k16_arch_putc(char c)
{
    if (pos8051 < 254) {
        log8051[pos8051++] = (u8)c;
        log8051[pos8051] = 0;
    }
    SBUF = (u8)c;
}

void k16_arch_halt(void)
{
    PCON |= 0x02;
    for (;;)
        ;
}

u8 k16_arch_id(void) { return 41; }
const char *k16_arch_name(void) { return "8051"; }
const char *k16_arch_drivers(void) { return "8051-uart,timer1,sfr-gpio"; }
u8 k16_arch_is_be(void) { return 1; }

void main(void)
{
    kcore16_main();
}
