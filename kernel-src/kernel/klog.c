// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

#define KLOG_CAP KCFG_KLOG_CAP

static k_spinlock klog_lock = K_SPINLOCK_INIT;
static char klog_buf[KLOG_CAP];
static UINT64 klog_head;
static UINT64 klog_tail;
static UINT64 klog_dropped;
static BOOLEAN klog_mirror_serial = TRUE;

static void klog_push_raw(const char *s, UINT64 len)
{
    for (UINT64 i = 0; i < len; ++i) {
        if (klog_head - klog_tail >= KLOG_CAP) {
            ++klog_tail;
            ++klog_dropped;
        }
        klog_buf[klog_head % KLOG_CAP] = s[i];
        ++klog_head;
    }
}

int k_log_write(UINT32 level, const char *msg)
{
    if (!msg)
        return K_EINVAL;
    static const char *const tags[4] = {"[DBG] ", "[INF] ", "[WRN] ", "[ERR] "};
    const char *tag = tags[level < 4 ? level : 1];
    UINT64 flags = k_spin_lock(&klog_lock);
    klog_push_raw(tag, 6);
    UINTN len = str_len(msg);
    klog_push_raw(msg, len);
    if (!len || msg[len - 1] != '\n')
        klog_push_raw("\n", 1);
    k_spin_unlock(&klog_lock, flags);
    if (klog_mirror_serial) {
        k_serial_write(tag, 6);
        k_serial_write(msg, len);
        if (!len || msg[len - 1] != '\n')
            k_serial_putc('\n');
    }
    return K_OK;
}

int k_log_read(UINT64 offset, char *out, UINT64 cap, UINT64 *read_out)
{
    if (!out || !cap)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&klog_lock);
    UINT64 avail = klog_head - klog_tail;
    if (offset >= avail) {
        if (read_out)
            *read_out = 0;
        k_spin_unlock(&klog_lock, flags);
        return K_OK;
    }
    UINT64 n = avail - offset;
    if (n > cap)
        n = cap;
    for (UINT64 i = 0; i < n; ++i)
        out[i] = klog_buf[(klog_tail + offset + i) % KLOG_CAP];
    if (read_out)
        *read_out = n;
    k_spin_unlock(&klog_lock, flags);
    return K_OK;
}

int k_log_stats(k_log_info *out)
{
    if (!out)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&klog_lock);
    out->capacity = KLOG_CAP;
    out->used = klog_head - klog_tail;
    out->total_written = klog_head;
    out->dropped = klog_dropped;
    k_spin_unlock(&klog_lock, flags);
    return K_OK;
}
