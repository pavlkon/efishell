// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

/* fixed-size power-of-two slab pools (32B..1024B), scaled by K_PROFILE */
static const UINT32 slab_sizes[6] = {32u, 64u, 128u, 256u, 512u, 1024u};

#if K_PROFILE == K_PROFILE_TINY
#define SLAB_MAX_OBJ 64u
#elif K_PROFILE == K_PROFILE_SMALL
#define SLAB_MAX_OBJ 256u
#else
#define SLAB_MAX_OBJ 1024u
#endif

static k_spinlock slab_lock = K_SPINLOCK_INIT;
static UINT8 slab_arena[KCFG_SLAB_POOLS][KCFG_SLAB_SLOTS][SLAB_MAX_OBJ];
static UINT64 slab_used_mask[KCFG_SLAB_POOLS][2];
static UINT64 slab_allocs;
static UINT64 slab_frees;
static UINT64 slab_live_bytes;

static int slot_is_used(UINT32 p, UINT32 s)
{
    return (slab_used_mask[p][s >> 6] & (1ULL << (s & 63u))) != 0;
}

static void slot_set(UINT32 p, UINT32 s, BOOLEAN used)
{
    if (used)
        slab_used_mask[p][s >> 6] |= (1ULL << (s & 63u));
    else
        slab_used_mask[p][s >> 6] &= ~(1ULL << (s & 63u));
}

void *k_slab_alloc(UINT32 bytes)
{
    if (!bytes)
        return NULL;
    UINT32 pool = KCFG_SLAB_POOLS;
    for (UINT32 p = 0; p < KCFG_SLAB_POOLS; ++p) {
        if (bytes <= slab_sizes[p] && slab_sizes[p] <= SLAB_MAX_OBJ) {
            pool = p;
            break;
        }
    }
    if (pool >= KCFG_SLAB_POOLS)
        return NULL;
    UINT64 fl = k_spin_lock(&slab_lock);
    for (UINT32 s = 0; s < KCFG_SLAB_SLOTS; ++s) {
        if (!slot_is_used(pool, s)) {
            slot_set(pool, s, TRUE);
            ++slab_allocs;
            slab_live_bytes += slab_sizes[pool];
            void *ptr = slab_arena[pool][s];
            k_spin_unlock(&slab_lock, fl);
            mem_zero(ptr, slab_sizes[pool]);
            return ptr;
        }
    }
    k_spin_unlock(&slab_lock, fl);
    return NULL;
}

int k_slab_free(void *ptr)
{
    if (!ptr)
        return K_EINVAL;
    UINTN addr = (UINTN)ptr;
    UINTN base = (UINTN)&slab_arena[0][0][0];
    UINTN end = base + sizeof(slab_arena);
    if (addr < base || addr >= end)
        return K_EINVAL;
    UINTN off = addr - base;
    UINTN pool_stride = (UINTN)KCFG_SLAB_SLOTS * SLAB_MAX_OBJ;
    UINT32 pool = (UINT32)(off / pool_stride);
    UINTN rem = off % pool_stride;
    if (rem % SLAB_MAX_OBJ != 0)
        return K_EINVAL;
    UINT32 slot = (UINT32)(rem / SLAB_MAX_OBJ);
    UINT64 fl = k_spin_lock(&slab_lock);
    if (!slot_is_used(pool, slot)) {
        k_spin_unlock(&slab_lock, fl);
        return K_EINVAL;
    }
    slot_set(pool, slot, FALSE);
    ++slab_frees;
    slab_live_bytes -= slab_sizes[pool];
    k_spin_unlock(&slab_lock, fl);
    return K_OK;
}

int k_slab_info_get(k_slab_info *out)
{
    if (!out)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&slab_lock);
    out->pools = KCFG_SLAB_POOLS;
    out->slots_per_pool = KCFG_SLAB_SLOTS;
    out->allocs = slab_allocs;
    out->frees = slab_frees;
    out->live_bytes = slab_live_bytes;
    out->arena_bytes = sizeof(slab_arena);
    k_spin_unlock(&slab_lock, fl);
    return K_OK;
}
