// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

typedef struct {
    BOOLEAN active;
    UINT64 fire_tick;
    UINT64 period_ticks;
    k_timer_cb cb;
    void *ctx;
} tw_slot;

static k_spinlock tw_lock = K_SPINLOCK_INIT;
static tw_slot tw_slots[KCFG_TIMER_MAX];
static UINT64 tw_ticks;
static UINT64 tw_fired;

int k_tw_add(UINT64 delay_ticks, UINT64 period_ticks, k_timer_cb cb, void *ctx, UINT32 *id_out)
{
    if (!cb || !delay_ticks)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&tw_lock);
    for (UINT32 i = 0; i < KCFG_TIMER_MAX; ++i) {
        if (!tw_slots[i].active) {
            tw_slots[i].active = TRUE;
            tw_slots[i].fire_tick = tw_ticks + delay_ticks;
            tw_slots[i].period_ticks = period_ticks;
            tw_slots[i].cb = cb;
            tw_slots[i].ctx = ctx;
            if (id_out)
                *id_out = i;
            k_spin_unlock(&tw_lock, fl);
            return K_OK;
        }
    }
    k_spin_unlock(&tw_lock, fl);
    return K_ENOMEM;
}

int k_tw_cancel(UINT32 id)
{
    if (id >= KCFG_TIMER_MAX)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&tw_lock);
    tw_slots[id].active = FALSE;
    k_spin_unlock(&tw_lock, fl);
    return K_OK;
}

void k_tw_tick(UINT64 delta)
{
    UINT64 fl = k_spin_lock(&tw_lock);
    tw_ticks += delta;
    for (UINT32 i = 0; i < KCFG_TIMER_MAX; ++i) {
        if (!tw_slots[i].active || tw_slots[i].fire_tick > tw_ticks)
            continue;
        k_timer_cb fn = tw_slots[i].cb;
        void *ctx = tw_slots[i].ctx;
        if (tw_slots[i].period_ticks)
            tw_slots[i].fire_tick = tw_ticks + tw_slots[i].period_ticks;
        else
            tw_slots[i].active = FALSE;
        ++tw_fired;
        k_spin_unlock(&tw_lock, fl);
        fn(ctx);
        fl = k_spin_lock(&tw_lock);
    }
    k_spin_unlock(&tw_lock, fl);
}

UINT64 k_tw_fired_count(void) { return tw_fired; }
