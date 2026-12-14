// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"

#define MAX_PIPES 16u
#define PIPE_BUF_SIZE 4096u
#define MAX_SHM 16u

typedef struct {
    BOOLEAN used;
    UINT32 head, tail, count;
    UINT8 buf[PIPE_BUF_SIZE];
} k_pipe_slot;

typedef struct {
    BOOLEAN used;
    UINT64 phys;
    UINT32 pages;
    UINT32 refs;
    char name[32];
} k_shm_slot;

static k_spinlock ipc_ext_lock = K_SPINLOCK_INIT;
static k_pipe_slot pipes[MAX_PIPES];
static k_shm_slot shms[MAX_SHM];

int k_pipe_create(UINT32 *id_out)
{
    if (!id_out)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&ipc_ext_lock);
    for (UINT32 i = 0; i < MAX_PIPES; ++i) {
        if (!pipes[i].used) {
            mem_zero(&pipes[i], sizeof(pipes[i]));
            pipes[i].used = TRUE;
            *id_out = i;
            k_spin_unlock(&ipc_ext_lock, flags);
            return K_OK;
        }
    }
    k_spin_unlock(&ipc_ext_lock, flags);
    return K_ENOSPC;
}

int k_pipe_write(UINT32 id, const void *src, UINT32 len, UINT32 *written_out)
{
    if (id >= MAX_PIPES || (!src && len))
        return K_EINVAL;
    const UINT8 *in = src;
    UINT64 flags = k_spin_lock(&ipc_ext_lock);
    if (!pipes[id].used) {
        k_spin_unlock(&ipc_ext_lock, flags);
        return K_ENOENT;
    }
    UINT32 w = 0;
    while (w < len && pipes[id].count < PIPE_BUF_SIZE) {
        pipes[id].buf[pipes[id].head] = in[w++];
        pipes[id].head = (pipes[id].head + 1u) % PIPE_BUF_SIZE;
        ++pipes[id].count;
    }
    if (written_out)
        *written_out = w;
    k_spin_unlock(&ipc_ext_lock, flags);
    return (len && !w) ? K_EAGAIN : K_OK;
}

int k_pipe_read(UINT32 id, void *dst, UINT32 cap, UINT32 *read_out)
{
    if (id >= MAX_PIPES || (!dst && cap))
        return K_EINVAL;
    UINT8 *out = dst;
    UINT64 flags = k_spin_lock(&ipc_ext_lock);
    if (!pipes[id].used) {
        k_spin_unlock(&ipc_ext_lock, flags);
        return K_ENOENT;
    }
    UINT32 r = 0;
    while (r < cap && pipes[id].count > 0) {
        out[r++] = pipes[id].buf[pipes[id].tail];
        pipes[id].tail = (pipes[id].tail + 1u) % PIPE_BUF_SIZE;
        --pipes[id].count;
    }
    if (read_out)
        *read_out = r;
    k_spin_unlock(&ipc_ext_lock, flags);
    return (cap && !r) ? K_EAGAIN : K_OK;
}

int k_pipe_close(UINT32 id)
{
    if (id >= MAX_PIPES)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&ipc_ext_lock);
    if (!pipes[id].used) {
        k_spin_unlock(&ipc_ext_lock, flags);
        return K_ENOENT;
    }
    pipes[id].used = FALSE;
    k_spin_unlock(&ipc_ext_lock, flags);
    return K_OK;
}

int k_shm_create(const char *name, UINT32 pages, UINT32 *id_out)
{
    if (!name || !name[0] || !pages || pages > 64 || !id_out)
        return K_EINVAL;
    UINT64 phys = k_pmm_alloc_pages(pages, 0);
    if (!phys)
        return K_ENOMEM;
    mem_zero((void *)(UINTN)phys, (UINTN)pages * K_PAGE_SIZE);
    UINT64 flags = k_spin_lock(&ipc_ext_lock);
    for (UINT32 i = 0; i < MAX_SHM; ++i) {
        if (shms[i].used && str_eq(shms[i].name, name)) {
            k_spin_unlock(&ipc_ext_lock, flags);
            k_pmm_free_pages(phys, pages);
            return K_EEXIST;
        }
    }
    for (UINT32 i = 0; i < MAX_SHM; ++i) {
        if (!shms[i].used) {
            shms[i].used = TRUE;
            shms[i].phys = phys;
            shms[i].pages = pages;
            shms[i].refs = 1;
            str_copy(shms[i].name, name, sizeof(shms[i].name));
            *id_out = i;
            k_spin_unlock(&ipc_ext_lock, flags);
            return K_OK;
        }
    }
    k_spin_unlock(&ipc_ext_lock, flags);
    k_pmm_free_pages(phys, pages);
    return K_ENOSPC;
}

int k_shm_info(UINT32 id, k_shm_desc *out)
{
    if (id >= MAX_SHM || !out)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&ipc_ext_lock);
    if (!shms[id].used) {
        k_spin_unlock(&ipc_ext_lock, flags);
        return K_ENOENT;
    }
    mem_zero(out, sizeof(*out));
    out->id = id;
    out->phys = shms[id].phys;
    out->bytes = (UINT64)shms[id].pages * K_PAGE_SIZE;
    out->refs = shms[id].refs;
    str_copy(out->name, shms[id].name, sizeof(out->name));
    k_spin_unlock(&ipc_ext_lock, flags);
    return K_OK;
}

int k_shm_destroy(UINT32 id)
{
    if (id >= MAX_SHM)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&ipc_ext_lock);
    if (!shms[id].used) {
        k_spin_unlock(&ipc_ext_lock, flags);
        return K_ENOENT;
    }
    UINT64 phys = shms[id].phys;
    UINT32 pages = shms[id].pages;
    shms[id].used = FALSE;
    k_spin_unlock(&ipc_ext_lock, flags);
    k_pmm_free_pages(phys, pages);
    return K_OK;
}
