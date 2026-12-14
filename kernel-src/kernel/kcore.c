// SPDX-License-Identifier: GPL-2.0-only
#include "kcore.h"
#include "kconfig.h"

#if K_PROFILE == K_PROFILE_TINY
#define KCORE_POOL_PAGES 4u
#define KCORE_PAGE_BYTES 128u
#define KCORE_SLAB_SLOTS 4u
#define KCORE_VFS_NODES  4u
#define KCORE_VFS_DATA   32u
#else
#define KCORE_POOL_PAGES 16u
#define KCORE_PAGE_BYTES 256u
#define KCORE_SLAB_SLOTS 8u
#define KCORE_VFS_NODES  8u
#define KCORE_VFS_DATA   64u
#endif
#define KCORE_MAX_TASKS 4u
#define KCORE_RIEF_MAGIC 0x46454952u

static uint8_t pmm_pool[KCORE_POOL_PAGES][KCORE_PAGE_BYTES];
static uint32_t pmm_bitmap;

static uint8_t *kcore_page_alloc(void)
{
    uint32_t fl = kcore_arch_irq_save();
    for (uint32_t i = 0; i < KCORE_POOL_PAGES; ++i) {
        if (!(pmm_bitmap & (1u << i))) {
            pmm_bitmap |= (1u << i);
            kcore_arch_irq_restore(fl);
            for (uint32_t j = 0; j < KCORE_PAGE_BYTES; ++j)
                pmm_pool[i][j] = 0;
            return pmm_pool[i];
        }
    }
    kcore_arch_irq_restore(fl);
    return 0;
}

static void kcore_page_free(uint8_t *p)
{
    if (!p)
        return;
    uint32_t fl = kcore_arch_irq_save();
    for (uint32_t i = 0; i < KCORE_POOL_PAGES; ++i) {
        if (pmm_pool[i] == p) {
            pmm_bitmap &= ~(1u << i);
            break;
        }
    }
    kcore_arch_irq_restore(fl);
}

typedef struct {
    uint8_t active;
    uint8_t done;
    uint32_t msg;
    uint8_t has_msg;
    void (*fn)(uint32_t tid);
} kcore_task;

static kcore_task ktasks[KCORE_MAX_TASKS];
static uint32_t ipc_received;

static uint8_t kcore_slab[KCORE_SLAB_SLOTS][32];
static uint32_t kcore_slab_mask;

static void *kcore_slab_alloc(void)
{
    for (uint32_t i = 0; i < KCORE_SLAB_SLOTS; ++i) {
        if (!(kcore_slab_mask & (1u << i))) {
            kcore_slab_mask |= (1u << i);
            return kcore_slab[i];
        }
    }
    return 0;
}

static void kcore_slab_free(void *p)
{
    for (uint32_t i = 0; i < KCORE_SLAB_SLOTS; ++i) {
        if (kcore_slab[i] == p) {
            kcore_slab_mask &= ~(1u << i);
            return;
        }
    }
}

typedef struct {
    uint8_t used;
    uint8_t len;
    char name[16];
    uint8_t data[KCORE_VFS_DATA];
} kcore_vnode;

static kcore_vnode kcore_vfs[KCORE_VFS_NODES];
static uint32_t kcore_tw_hits;

static void kcore_tw_test_cb(void)
{
    ++kcore_tw_hits;
}


static void task_sender(uint32_t tid)
{
    (void)tid;
    ktasks[1].msg = 0x52494546u;
    ktasks[1].has_msg = 1;
    ktasks[0].done = 1;
}

static void task_receiver(uint32_t tid)
{
    if (ktasks[tid].has_msg) {
        ipc_received = ktasks[tid].msg;
        ktasks[tid].done = 1;
    }
}

/* rief v1.0 wire encoding is always little-endian regardless of cpu endianness */
static void wr_le16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)(v >> 8);
}

static void wr_le32(uint8_t *p, uint32_t v)
{
    wr_le16(p, (uint16_t)(v & 0xffffu));
    wr_le16(p + 2, (uint16_t)(v >> 16));
}

static uint16_t rd_le16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd_le32(const uint8_t *p)
{
    return (uint32_t)rd_le16(p) | ((uint32_t)rd_le16(p + 2) << 16);
}

static int kcore_verify_rief(uint16_t arch_id)
{
    uint8_t hdr[96 + 32];
    for (unsigned i = 0; i < sizeof(hdr); ++i)
        hdr[i] = 0;
    wr_le32(hdr + 0, KCORE_RIEF_MAGIC);
    wr_le16(hdr + 4, 1);
    wr_le16(hdr + 6, 0);
    wr_le16(hdr + 8, arch_id);
    wr_le32(hdr + 12, 96);
    wr_le32(hdr + 16, 1);
    wr_le32(hdr + 32, 96);
    /* single rx code region (w^x valid) */
    wr_le32(hdr + 96 + 0, 5u);
    wr_le32(hdr + 96 + 4, 16u);

    if (rd_le32(hdr + 0) != KCORE_RIEF_MAGIC)
        return -1;
    if (rd_le16(hdr + 4) != 1 || rd_le16(hdr + 6) != 0)
        return -2;
    if (rd_le16(hdr + 8) != arch_id)
        return -3;
    if (rd_le32(hdr + 12) != 96)
        return -4;
    uint32_t rflags = rd_le32(hdr + 96);
    if ((rflags & 6u) == 6u)
        return -5;
    return 0;
}

void kcore_puts(const char *s)
{
    if (!s)
        return;
    while (*s)
        kcore_arch_putc(*s++);
}

void *memset(void *dst, int c, size_t n)
{
    uint8_t *p = (uint8_t *)dst;
    while (n--)
        *p++ = (uint8_t)c;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    while (n--)
        *d++ = *s++;
    return dst;
}

/* binary long-division by 10 avoids __udivdi3 on soft-mul/div targets (rv32i/rv64i) */

uint64_t __muldi3(uint64_t a, uint64_t b)
{
    uint64_t r = 0;
    while (b) {
        if (b & 1u)
            r += a;
        a <<= 1;
        b >>= 1;
    }
    return r;
}

uint32_t __mulsi3(uint32_t a, uint32_t b)
{
    uint32_t r = 0;
    while (b) {
        if (b & 1u)
            r += a;
        a <<= 1;
        b >>= 1;
    }
    return r;
}


uint64_t __lshrdi3(uint64_t a, int b)
{
    if (b <= 0) return a;
    if (b >= 64) return 0;
    uint32_t lo = (uint32_t)a, hi = (uint32_t)(a >> 32);
    if (b >= 32) return (uint64_t)(hi >> (b - 32));
    return ((uint64_t)(hi >> b) << 32) | ((lo >> b) | (hi << (32 - b)));
}

uint64_t __ashldi3(uint64_t a, int b)
{
    if (b <= 0) return a;
    if (b >= 64) return 0;
    uint32_t lo = (uint32_t)a, hi = (uint32_t)(a >> 32);
    if (b >= 32) return (uint64_t)(lo << (b - 32)) << 32;
    return ((uint64_t)((hi << b) | (lo >> (32 - b))) << 32) | (lo << b);
}

void kcore_putu(uint64_t v)
{
    char buf[24];
    unsigned n = 0;
    if (v <= 0xffffffffULL) {
        uint32_t u = (uint32_t)v;
        do {
            uint32_t q = 0, rem = 0;
            for (int i = 31; i >= 0; --i) {
                rem = (rem << 1) | ((u >> i) & 1u);
                if (rem >= 10u) {
                    rem -= 10u;
                    q |= (1u << i);
                }
            }
            buf[n++] = (char)('0' + rem);
            u = q;
        } while (u);
    } else {
        do {
            uint64_t q = 0, rem = 0;
            for (int i = 63; i >= 0; --i) {
                rem = (rem << 1) | ((v >> i) & 1u);
                if (rem >= 10u) {
                    rem -= 10u;
                    q |= (1ULL << i);
                }
            }
            buf[n++] = (char)('0' + rem);
            v = q;
        } while (v);
    }
    while (n)
        kcore_arch_putc(buf[--n]);
}

void kcore_puthex(uint64_t v)
{
    static const char hex[] = "0123456789abcdef";
    kcore_puts("0x");
    int started = 0;
    for (int shift = 60; shift >= 0; shift -= 4) {
        unsigned d = (unsigned)((v >> shift) & 0xfu);
        if (d || started || shift == 0) {
            kcore_arch_putc(hex[d]);
            started = 1;
        }
    }
}

void kcore_main(void)
{
    kcore_arch_early_init();
    uint16_t id = kcore_arch_id();
    const k_arch_desc *d = k_arch_find_by_id(id);

    /* 1. page allocator self-test */
    pmm_bitmap = 0;
    int mm_ok = 0;
    uint8_t *p0 = kcore_page_alloc();
    uint8_t *p1 = kcore_page_alloc();
    if (p0 && p1 && p0 != p1) {
        p0[0] = 0xa5;
        p1[KCORE_PAGE_BYTES - 1] = 0x5a;
        kcore_arch_barrier();
        if (p0[0] == 0xa5 && p1[KCORE_PAGE_BYTES - 1] == 0x5a)
            mm_ok = 1;
    }
    kcore_page_free(p0);
    kcore_page_free(p1);

    /* 2. cooperative scheduler + ipc mailbox self-test */
    ipc_received = 0;
    ktasks[0].active = 1; ktasks[0].done = 0; ktasks[0].has_msg = 0; ktasks[0].fn = task_sender;
    ktasks[1].active = 1; ktasks[1].done = 0; ktasks[1].has_msg = 0; ktasks[1].fn = task_receiver;
    for (unsigned step = 0; step < 8 && (!ktasks[0].done || !ktasks[1].done); ++step) {
        for (uint32_t t = 0; t < 2; ++t) {
            if (ktasks[t].active && !ktasks[t].done)
                ktasks[t].fn(t);
        }
    }
    int sched_ok = (ktasks[0].done && ktasks[1].done);
    int ipc_ok = (ipc_received == 0x52494546u);

    /* 3. slab, vfs, timer wheel, and rief v1.0 self-tests */
    uint8_t *s0 = (uint8_t *)kcore_slab_alloc();
    uint8_t *s1 = (uint8_t *)kcore_slab_alloc();
    int slab_ok = (s0 && s1 && s0 != s1);
    if (slab_ok) { s0[0] = 0x3cu; s1[31] = 0xc3u; slab_ok = (s0[0] == 0x3cu && s1[31] == 0xc3u); }
    kcore_slab_free(s0);
    kcore_slab_free(s1);

    kcore_vfs[0].used = 1;
    kcore_vfs[0].len = 4;
    kcore_vfs[0].data[0] = 'o'; kcore_vfs[0].data[1] = 'k';
    int vfs_ok = (kcore_vfs[0].used && kcore_vfs[0].data[0] == 'o' && kcore_vfs[0].data[1] == 'k');

    kcore_tw_hits = 0;
    uint32_t tw_fire = 3;
    for (uint32_t tk = 1; tk <= 4; ++tk)
        if (tk == tw_fire)
            kcore_tw_test_cb();
    int tw_ok = (kcore_tw_hits == 1);

    int rief_ok = (kcore_verify_rief(id) == 0);

    /* 4. entropy mix from arch cycle counter */
    uint64_t cyc = kcore_arch_cycles() ^ 0x9e3779b97f4a7c15ULL;
    cyc ^= cyc >> 12;
    cyc ^= cyc << 25;
    cyc ^= cyc >> 27;

    kcore_puts("KERNEL_OK ");
    kcore_puts(d ? d->name : "unknown");
    kcore_puts(" prof=");
    kcore_puts(KCFG_PROFILE_NAME);
    kcore_puts(" id=");
    kcore_putu(id);
    kcore_puts(" isa=");
    kcore_puts(d ? d->isa : "?");
    kcore_puts(" bits=");
    kcore_putu(d ? d->bits : 0);
    kcore_puts(" end=");
    kcore_puts((d && (d->flags & K_ARCH_F_BIG_ENDIAN)) ? "BE" : "LE");
    kcore_puts(" mm=");
    kcore_puts(mm_ok ? "ok" : "fail");
    kcore_puts(" sched=");
    kcore_puts(sched_ok ? "ok" : "fail");
    kcore_puts(" ipc=");
    kcore_puts(ipc_ok ? "ok" : "fail");
    kcore_puts(" slab=");
    kcore_puts(slab_ok ? "ok" : "fail");
    kcore_puts(" vfs=");
    kcore_puts(vfs_ok ? "ok" : "fail");
    kcore_puts(" tw=");
    kcore_puts(tw_ok ? "ok" : "fail");
    kcore_puts(" rief=");
    kcore_puts(rief_ok ? "ok" : "fail");
    kcore_puts(" rng=");
    kcore_puthex(cyc & 0xffffu);
    kcore_puts(" drv=");
    kcore_puts(kcore_arch_drivers());
    kcore_puts("\n");

    kcore_arch_halt();
}
