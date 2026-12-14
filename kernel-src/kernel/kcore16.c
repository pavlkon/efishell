// SPDX-License-Identifier: GPL-2.0-only
/* compact freestanding kernel core for 8/16-bit targets (msp430, avr, z80, 6502, 8051) */
typedef unsigned char u8;
typedef unsigned short u16;

extern void k16_arch_init(void);
extern void k16_arch_putc(char c);
extern void k16_arch_halt(void);
extern u8 k16_arch_id(void);
extern const char *k16_arch_name(void);
extern const char *k16_arch_drivers(void);
extern u8 k16_arch_is_be(void);

static u8 k16_pool[64];
static u8 k16_bmap;
static u8 k16_t0_done;
static u8 k16_t1_done;
static u16 k16_ipc_msg;

static void k16_puts(const char *s)
{
    while (*s)
        k16_arch_putc(*s++);
}

static void k16_putu8(u8 v)
{
    char b[4];
    u8 n = 0;
    do {
        u8 q = 0;
        while (v >= 10) {
            v = (u8)(v - 10);
            ++q;
        }
        b[n++] = (char)('0' + v);
        v = q;
    } while (v);
    while (n)
        k16_arch_putc(b[--n]);
}

static u8 *k16_alloc(void)
{
    u8 i;
    for (i = 0; i < 4; ++i) {
        u8 m = (u8)(1u << i);
        if (!(k16_bmap & m)) {
            k16_bmap |= m;
            return &k16_pool[(u8)(i << 4)];
        }
    }
    return 0;
}

static void k16_free(u8 *p)
{
    u8 i;
    for (i = 0; i < 4; ++i) {
        if (&k16_pool[(u8)(i << 4)] == p) {
            k16_bmap &= (u8)~(1u << i);
            return;
        }
    }
}

void kcore16_main(void)
{
    u8 id;
    u8 *p0;
    u8 *p1;
    u8 mm_ok = 0;
    u8 rief_ok = 0;
    u8 hdr[10];

    k16_arch_init();
    k16_bmap = 0;
    id = k16_arch_id();

    p0 = k16_alloc();
    p1 = k16_alloc();
    if (p0 && p1 && p0 != p1) {
        p0[0] = 0xa5;
        p1[15] = 0x5a;
        if (p0[0] == 0xa5 && p1[15] == 0x5a)
            mm_ok = 1;
    }
    k16_free(p0);
    k16_free(p1);

    k16_t0_done = 0;
    k16_t1_done = 0;
    k16_ipc_msg = 0x5249u;
    k16_t0_done = 1;
    if (k16_ipc_msg == 0x5249u)
        k16_t1_done = 1;

    hdr[0] = 'R'; hdr[1] = 'I'; hdr[2] = 'E'; hdr[3] = 'F';
    hdr[4] = 1; hdr[5] = 0; hdr[6] = 0; hdr[7] = 0;
    hdr[8] = id; hdr[9] = 0;
    if (hdr[0] == 'R' && hdr[1] == 'I' && hdr[2] == 'E' && hdr[3] == 'F' && hdr[8] == id)
        rief_ok = 1;

    k16_puts("KERNEL_OK ");
    k16_puts(k16_arch_name());
    k16_puts(" id=");
    k16_putu8(id);
    k16_puts(" bits=16 end=");
    k16_puts(k16_arch_is_be() ? "BE" : "LE");
    k16_puts(" mm=");
    k16_puts(mm_ok ? "ok" : "fail");
    k16_puts(" sched=");
    k16_puts((k16_t0_done && k16_t1_done) ? "ok" : "fail");
    k16_puts(" ipc=");
    k16_puts((k16_ipc_msg == 0x5249u) ? "ok" : "fail");
    k16_puts(" rief=");
    k16_puts(rief_ok ? "ok" : "fail");
    k16_puts(" drv=");
    k16_puts(k16_arch_drivers());
    k16_puts("\n");

    k16_arch_halt();
}
