// SPDX-License-Identifier: GPL-2.0-only
typedef unsigned char u8;
#define UCSR0A (*(volatile u8 *)0xc0)
#define UCSR0B (*(volatile u8 *)0xc1)
#define UCSR0C (*(volatile u8 *)0xc2)
#define UBRR0L (*(volatile u8 *)0xc4)
#define UDR0   (*(volatile u8 *)0xc6)

void k16_arch_init(void)
{
    UBRR0L = 103;
    UCSR0B = 0x08;
    UCSR0C = 0x06;
}

void k16_arch_putc(char c)
{
    while (!(UCSR0A & 0x20))
        ;
    UDR0 = (u8)c;
}

void k16_arch_halt(void)
{
    __asm__ volatile("cli");
    for (;;)
        __asm__ volatile("sleep");
}

u8 k16_arch_id(void) { return 38; }
const char *k16_arch_name(void) { return "avr"; }
const char *k16_arch_drivers(void) { return "usart0,timer0,wdt"; }
u8 k16_arch_is_be(void) { return 0; }
