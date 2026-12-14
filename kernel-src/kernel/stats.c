// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

int k_profile_info_get(k_profile_info *out)
{
    if (!out)
        return K_EINVAL;
    mem_zero(out, sizeof(*out));
    out->profile_id = K_PROFILE;
    out->ram_budget_bytes = KCFG_RAM_BUDGET_BYTES;
    out->klog_cap = KCFG_KLOG_CAP;
    out->vfs_max_nodes = KCFG_VFS_MAX_NODES;
    out->slab_pools = KCFG_SLAB_POOLS;
    out->slab_slots = KCFG_SLAB_SLOTS;
    out->timer_max = KCFG_TIMER_MAX;
    str_copy(out->name, KCFG_PROFILE_NAME, sizeof(out->name));
    return K_OK;
}
