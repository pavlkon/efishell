// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

typedef struct {
    BOOLEAN used;
    UINT32 type;
    UINT32 size;
    char path[48];
    UINT8 data[KCFG_VFS_NODE_DATA];
} vfs_node;

static k_spinlock vfs_lock = K_SPINLOCK_INIT;
static vfs_node vfs_nodes[KCFG_VFS_MAX_NODES];
static BOOLEAN vfs_ready;

static BOOLEAN ramfs_streq(const char *a, const char *b)
{
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static int vfs_find_locked(const char *path)
{
    for (UINT32 i = 0; i < KCFG_VFS_MAX_NODES; ++i) {
        if (vfs_nodes[i].used && (!ramfs_streq(vfs_nodes[i].path, path)))
            return (int)i;
    }
    return -1;
}

int k_ramfs_init(void)
{
    UINT64 fl = k_spin_lock(&vfs_lock);
    mem_zero(vfs_nodes, sizeof(vfs_nodes));
    vfs_ready = TRUE;
    k_spin_unlock(&vfs_lock, fl);
    k_ramfs_create("/dev/null", K_RAMFS_DEV);
    k_ramfs_create("/dev/zero", K_RAMFS_DEV);
    k_ramfs_create("/dev/random", K_RAMFS_DEV);
    k_ramfs_create("/proc/profile", K_RAMFS_FILE);
    k_ramfs_write("/proc/profile", KCFG_PROFILE_NAME, (UINT32)str_len(KCFG_PROFILE_NAME));
    return K_OK;
}

int k_ramfs_create(const char *path, UINT32 type)
{
    if (!path || path[0] != '/')
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&vfs_lock);
    if (!vfs_ready) {
        k_spin_unlock(&vfs_lock, fl);
        return K_ENOENT;
    }
    if (vfs_find_locked(path) >= 0) {
        k_spin_unlock(&vfs_lock, fl);
        return K_OK;
    }
    for (UINT32 i = 0; i < KCFG_VFS_MAX_NODES; ++i) {
        if (!vfs_nodes[i].used) {
            mem_zero(&vfs_nodes[i], sizeof(vfs_nodes[i]));
            vfs_nodes[i].used = TRUE;
            vfs_nodes[i].type = type;
            str_copy(vfs_nodes[i].path, path, sizeof(vfs_nodes[i].path));
            k_spin_unlock(&vfs_lock, fl);
            return K_OK;
        }
    }
    k_spin_unlock(&vfs_lock, fl);
    return K_ENOMEM;
}

int k_ramfs_write(const char *path, const void *src, UINT32 len)
{
    if (!path || (!src && len))
        return K_EINVAL;
    if ((!ramfs_streq(path, "/dev/null")))
        return K_OK;
    UINT64 fl = k_spin_lock(&vfs_lock);
    int idx = vfs_find_locked(path);
    if (idx < 0) {
        k_spin_unlock(&vfs_lock, fl);
        return K_ENOENT;
    }
    UINT32 n = len > KCFG_VFS_NODE_DATA ? KCFG_VFS_NODE_DATA : len;
    if (n)
        mem_copy(vfs_nodes[idx].data, src, n);
    vfs_nodes[idx].size = n;
    k_spin_unlock(&vfs_lock, fl);
    return K_OK;
}

int k_ramfs_read(const char *path, void *dst, UINT32 cap, UINT32 *read_out)
{
    if (!path || !dst)
        return K_EINVAL;
    if ((!ramfs_streq(path, "/dev/null"))) {
        if (read_out)
            *read_out = 0;
        return K_OK;
    }
    if ((!ramfs_streq(path, "/dev/zero"))) {
        mem_zero(dst, cap);
        if (read_out)
            *read_out = cap;
        return K_OK;
    }
    if ((!ramfs_streq(path, "/dev/random"))) {
        int e = k_rng_fill(dst, cap);
        if (read_out)
            *read_out = e ? 0 : cap;
        return e;
    }
    UINT64 fl = k_spin_lock(&vfs_lock);
    int idx = vfs_find_locked(path);
    if (idx < 0) {
        k_spin_unlock(&vfs_lock, fl);
        return K_ENOENT;
    }
    UINT32 n = vfs_nodes[idx].size < cap ? vfs_nodes[idx].size : cap;
    if (n)
        mem_copy(dst, vfs_nodes[idx].data, n);
    if (read_out)
        *read_out = n;
    k_spin_unlock(&vfs_lock, fl);
    return K_OK;
}

int k_ramfs_stat(const char *path, k_ramfs_stat_info *out)
{
    if (!path || !out)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&vfs_lock);
    int idx = vfs_find_locked(path);
    if (idx < 0) {
        k_spin_unlock(&vfs_lock, fl);
        return K_ENOENT;
    }
    out->type = vfs_nodes[idx].type;
    out->size = vfs_nodes[idx].size;
    out->capacity = KCFG_VFS_NODE_DATA;
    k_spin_unlock(&vfs_lock, fl);
    return K_OK;
}

UINT32 k_ramfs_node_count(void)
{
    UINT32 n = 0;
    UINT64 fl = k_spin_lock(&vfs_lock);
    for (UINT32 i = 0; i < KCFG_VFS_MAX_NODES; ++i)
        if (vfs_nodes[i].used)
            ++n;
    k_spin_unlock(&vfs_lock, fl);
    return n;
}
