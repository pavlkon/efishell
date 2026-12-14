// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"

#ifdef KCORE_LINUX_USER
static inline long s390_sc3(long nr, long a, long b, long c)
{
    register long r1 __asm__("r1") = nr;
    register long r2 __asm__("r2") = a;
    register long r3 __asm__("r3") = b;
    register long r4 __asm__("r4") = c;
    __asm__ volatile("svc 0" : "+r"(r2) : "r"(r1), "r"(r3), "r"(r4) : "memory");
    return r2;
}
void kcore_arch_early_init(void) {}
void kcore_arch_putc(char c) { s390_sc3(4, 1, (long)&c, 1); }
void kcore_arch_halt(void) { s390_sc3(248, 0, 0, 0); for (;;) ; }
#else
extern void s390x_servc(uint32_t cmd, uint64_t addr);
extern void s390x_halt_psw(const void *psw);
static uint8_t sccb[4096] __attribute__((aligned(4096)));
static char line_buf[256];
static uint32_t line_len;

static void sclp_flush(void)
{
    if (!line_len)
        return;
    for (unsigned i = 0; i < 64; ++i)
        sccb[i] = 0;
    /* sclp ascii console event type is 0x1a */
    uint16_t ev_len = (uint16_t)(4 + line_len);
    uint16_t tot_len = (uint16_t)(8 + ev_len);
    sccb[0] = (uint8_t)(tot_len >> 8);
    sccb[1] = (uint8_t)(tot_len & 0xff);
    sccb[8] = (uint8_t)(ev_len >> 8);
    sccb[9] = (uint8_t)(ev_len & 0xff);
    sccb[10] = 0x1a;
    for (uint32_t i = 0; i < line_len; ++i)
        sccb[12 + i] = (uint8_t)line_buf[i];
    s390x_servc(0x00760005u, (uint64_t)(uintptr_t)sccb);
    line_len = 0;
}

void kcore_arch_early_init(void)
{
    for (unsigned i = 0; i < 32; ++i)
        sccb[i] = 0;
    sccb[1] = 24;
    sccb[11] = 4;
    sccb[15] = 0x40;
    sccb[19] = 0x40;
    s390x_servc(0x00780005u, (uint64_t)(uintptr_t)sccb);
    line_len = 0;
}

void kcore_arch_putc(char c)
{
    if (line_len < sizeof(line_buf) - 1)
        line_buf[line_len++] = c;
    if (c == '\n' || line_len >= sizeof(line_buf) - 1)
        sclp_flush();
}

void kcore_arch_halt(void)
{
    sclp_flush();
    static const uint64_t wait_psw[2] __attribute__((aligned(16))) = {
        0x0002000180000000ULL, 0x0000000000000000ULL
    };
    s390x_halt_psw(wait_psw);
    for (;;)
        ;
}
#endif

uint64_t kcore_arch_cycles(void)
{
    static uint64_t c;
    return ++c * 128ULL;
}
uint32_t kcore_arch_irq_save(void) { return 0; }
void kcore_arch_irq_restore(uint32_t fl) { (void)fl; }
void kcore_arch_barrier(void) { __asm__ volatile("bcr 14, 0" ::: "memory"); }
uint16_t kcore_arch_id(void) { return RIEF_ARCH_S390X; }
const char *kcore_arch_drivers(void) { return "sclp-console,stckf,ccw-virtio"; }
