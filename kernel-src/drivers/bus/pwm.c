// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

/* generic mmio pwm channel: +0x00 period, +0x04 duty, +0x08 ctrl */
typedef struct {
    UINT64 mmio_base;
    UINT32 period_ns;
    UINT32 duty_ns;
    BOOLEAN enabled;
    BOOLEAN used;
} pwm_ch;

static k_spinlock pwm_lock = K_SPINLOCK_INIT;
static pwm_ch pwm_chs[KCFG_PWM_MAX];

int k_pwm_register(UINT64 mmio_base, UINT32 *ch_out)
{
    UINT64 fl = k_spin_lock(&pwm_lock);
    for (UINT32 i = 0; i < KCFG_PWM_MAX; ++i) {
        if (!pwm_chs[i].used) {
            mem_zero(&pwm_chs[i], sizeof(pwm_chs[i]));
            pwm_chs[i].mmio_base = mmio_base;
            pwm_chs[i].used = TRUE;
            if (ch_out)
                *ch_out = i;
            k_spin_unlock(&pwm_lock, fl);
            return K_OK;
        }
    }
    k_spin_unlock(&pwm_lock, fl);
    return K_ENOMEM;
}

int k_pwm_config(UINT32 ch, UINT32 period_ns, UINT32 duty_ns, BOOLEAN enable)
{
    if (ch >= KCFG_PWM_MAX || !pwm_chs[ch].used || !period_ns || duty_ns > period_ns)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&pwm_lock);
    pwm_ch *p = &pwm_chs[ch];
    p->period_ns = period_ns;
    p->duty_ns = duty_ns;
    p->enabled = enable;
    if (p->mmio_base) {
        *(volatile UINT32 *)(UINTN)(p->mmio_base + 0x00u) = period_ns;
        *(volatile UINT32 *)(UINTN)(p->mmio_base + 0x04u) = duty_ns;
        *(volatile UINT32 *)(UINTN)(p->mmio_base + 0x08u) = enable ? 1u : 0u;
    }
    k_spin_unlock(&pwm_lock, fl);
    return K_OK;
}
