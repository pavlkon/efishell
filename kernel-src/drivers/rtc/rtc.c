// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"

#define CMOS_ADDR 0x70u
#define CMOS_DATA 0x71u

static BOOLEAN rtc_ready;
static UINT64 rtc_boot_epoch;

static UINT8 cmos_read(UINT8 reg)
{
    /* bit 7 masks nmi on pc/at cmos index port */
    arch_out8(CMOS_ADDR, (UINT8)(0x80u | reg));
    return arch_in8(CMOS_DATA);
}

static UINT8 bcd_to_bin(UINT8 v) { return (UINT8)((v & 0x0fu) + ((v >> 4) * 10u)); }

static BOOLEAN is_leap(UINT32 y) { return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0); }

static UINT64 calendar_to_epoch(const k_rtc_time *t)
{
    static const UINT16 mdays[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    if (t->year < 1970 || t->month < 1 || t->month > 12 || t->day < 1 || t->day > 31)
        return 0;
    UINT64 days = 0;
    for (UINT32 y = 1970; y < t->year; ++y)
        days += is_leap(y) ? 366 : 365;
    days += mdays[t->month - 1];
    if (t->month > 2 && is_leap(t->year))
        ++days;
    days += (UINT64)(t->day - 1);
    return days * 86400ULL + (UINT64)t->hour * 3600ULL + (UINT64)t->minute * 60ULL + t->second;
}

int k_rtc_get(k_rtc_time *out)
{
    if (!out)
        return K_EINVAL;
    UINT8 s1, m1, h1, d1, mo1, y1, c1;
    UINT8 s2, m2, h2, d2, mo2, y2, c2;
    UINT8 reg_b;
    /* double-read until consecutive snapshots match outside uip window */
    for (UINT32 tries = 0; tries < 64; ++tries) {
        while (cmos_read(0x0a) & 0x80u)
            arch_pause();
        s1 = cmos_read(0x00);
        m1 = cmos_read(0x02);
        h1 = cmos_read(0x04);
        d1 = cmos_read(0x07);
        mo1 = cmos_read(0x08);
        y1 = cmos_read(0x09);
        c1 = cmos_read(0x32);
        while (cmos_read(0x0a) & 0x80u)
            arch_pause();
        s2 = cmos_read(0x00);
        m2 = cmos_read(0x02);
        h2 = cmos_read(0x04);
        d2 = cmos_read(0x07);
        mo2 = cmos_read(0x08);
        y2 = cmos_read(0x09);
        c2 = cmos_read(0x32);
        if (s1 == s2 && m1 == m2 && h1 == h2 && d1 == d2 && mo1 == mo2 && y1 == y2 && c1 == c2)
            break;
    }
    reg_b = cmos_read(0x0b);
    BOOLEAN pm = (h1 & 0x80u) != 0;
    if (!(reg_b & 0x04u)) {
        s1 = bcd_to_bin(s1);
        m1 = bcd_to_bin(m1);
        h1 = bcd_to_bin(h1 & 0x7fu);
        d1 = bcd_to_bin(d1);
        mo1 = bcd_to_bin(mo1);
        y1 = bcd_to_bin(y1);
        c1 = bcd_to_bin(c1);
    } else {
        h1 &= 0x7fu;
    }
    if (!(reg_b & 0x02u) && pm)
        h1 = (UINT8)((h1 + 12u) % 24u);
    UINT16 century = (c1 >= 19 && c1 <= 21) ? (UINT16)(c1 * 100u) : 2000u;
    mem_zero(out, sizeof(*out));
    out->year = (UINT16)(century + y1);
    out->month = mo1;
    out->day = d1;
    out->hour = h1;
    out->minute = m1;
    out->second = s1;
    out->epoch = calendar_to_epoch(out);
    str_copy(out->driver, "mc146818", sizeof(out->driver));
    return K_OK;
}

int k_rtc_init(void)
{
    k_rtc_time t;
    if (k_rtc_get(&t) != K_OK || t.year < 2000)
        return K_EIO;
    rtc_boot_epoch = t.epoch;
    rtc_ready = TRUE;
    return K_OK;
}

UINT64 k_rtc_epoch(void)
{
    k_rtc_time t;
    if (rtc_ready && k_rtc_get(&t) == K_OK && t.epoch)
        return t.epoch;
    return rtc_boot_epoch + k_uptime_ms() / 1000ULL;
}
